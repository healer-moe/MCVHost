#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <semaphore.h>
#include <unistd.h>
#include <stdint.h>
#include <string.h>
#include <pthread.h>

#define SERVER_PORT 8080
#define QUEUE_SIZE 10

unsigned long DEL_QUEUE[QUEUE_SIZE] = {[0 ... QUEUE_SIZE-1] = 0};
unsigned long THREADS[QUEUE_SIZE][2] = {[0 ... QUEUE_SIZE-1] = {0,0}};
int THREADS_TOP = 0;
int DEL_QUEQE_TOP= 0;
int RUN=1;
int listen_fd;
sem_t thread_top_fresh;
sem_t thread_top_reload;
sem_t thread_del_queue;

 int varint(char* buffer, int32_t* value){
	*value = 0;
	int position = 0;
	while(1){
		*value |= (buffer[position/7] & 0x7F) << position;
		if (!(buffer[position/7] & 0x80)) break;
		position+=7;
		if (position>=32) {
			errno=ERANGE;
			return -1;
		}
	}
	return position/7+1;
}

// Handle remote server to client forwarding
void* ferry(void* arg){
	int conn_fd = ((int*)arg)[0];
	int sfd = ((int*)arg)[1];
	free(arg);
	char buffer[1024] = {0};
	while (RUN){
		memset(buffer, 0, 1024*sizeof(char));
		int len = recv(sfd, buffer, 1024, 0);
		if (len==0) break;
		send(conn_fd, buffer, len, MSG_NOSIGNAL);
	}
	return NULL;
}

// Handle client to remote server forwarding after checking initial Minecraft handshake
void* handle(void* arg){
	int conn_fd = *(int*)arg;
	free(arg);
	pthread_t ferrythread;
	int uplink = 0;
	int sfd;
	char buffer[1024] = {0};
	while (RUN){
		memset(buffer, 0, 1024*sizeof(char));
		int len = recv(conn_fd, buffer, 1024, 0);
		if (len==0) break;
		if (!uplink){
			for (int i=0; i<len; i++){
				if (i%8==0) printf("\n %03d: ",i/8);
				printf("%02hhx ",buffer[i]);
			}
			printf("\n");
			for (int i=0; i<len; i++){
				if (i%8==0) printf("\n %03d: ",i/8);
				if (buffer[i]>31 && buffer[i]<127)
					printf("%c ",buffer[i]);
				else
					printf("  ");
			}
			printf("\n");
			int32_t msglen = 0;
			int lenlen = varint(buffer, &msglen);
			printf("Message length: %d\n", msglen);
			if (buffer[lenlen]==0x00){
				int cpos = lenlen+1;
				printf("Handshake received\n");
				int32_t protover = 0;
				int temp;
				temp = varint(&buffer[cpos], &protover);
				if (temp<0){
					perror("VarInt Error");
				} else {
					printf("Protocol version: %d\n", protover);
					cpos+=temp;
					int32_t strlen = 0;
					temp = varint(&buffer[cpos], &strlen);
					if (temp<0){
						perror("VarInt Error");
					} else {
						printf("String length: %d\n", strlen);
						cpos+=temp;
						char* server = malloc(strlen+1);
						server[strlen]=0;
						strncpy(server, &buffer[cpos], strlen);
						printf("Server: %s\n", server);
						struct addrinfo hints = {
							.ai_family = AF_UNSPEC,
							.ai_socktype = SOCK_STREAM,
							.ai_flags = 0,
							.ai_protocol = 0
						};
						struct addrinfo *result, *rp;
						free(server);
						char testserver[] = "mc.hlr.moe";
						char port[] = "25565";
						if (getaddrinfo(testserver, port, &hints, &result)!=0){
							fprintf(stderr, "Lookup error: %d [%s]\n", errno, strerror(errno));
						} else {
							for (rp = result; rp != NULL; rp = rp->ai_next){
								sfd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
								if (sfd==-1) continue;
								void *ptr;
								switch (rp->ai_family){
									case AF_INET:
										ptr = &((struct sockaddr_in *) rp->ai_addr)->sin_addr;
										break;
									case AF_INET6:
										ptr = &((struct sockaddr_in6 *) rp->ai_addr)->sin6_addr;
										break;
								}
								char ip[INET6_ADDRSTRLEN] = {0};
								inet_ntop(rp->ai_addr->sa_family, ptr, ip, INET6_ADDRSTRLEN);
								printf("Address: %s\n", ip);
								if (connect(sfd, rp->ai_addr, rp->ai_addrlen) != -1){
									uplink = 1;
									int *args = malloc(sizeof(int)*2);
									args[0]=conn_fd;
									args[1]=sfd;
									pthread_create(&ferrythread, NULL, &ferry, args);
									break;
								} else {
									fprintf(stderr, "Could not connect: %d [%s]\n", errno, strerror(errno));
								}
								close(sfd);
							}
							if (rp == NULL){
								fprintf(stderr, "Could not connect to any\n");
								break;
							}
							freeaddrinfo(result);
						}
					}
				}
			} else {
				break;
			}
		}
		send(sfd, buffer, len, MSG_NOSIGNAL);

	}
	if (uplink){
		shutdown(sfd, SHUT_RDWR);
		pthread_join(ferrythread, NULL);
		close(sfd);
	}
	sem_wait(&thread_del_queue);
	DEL_QUEUE[DEL_QUEQE_TOP]=pthread_self();
	DEL_QUEQE_TOP++;
	sem_post(&thread_del_queue);
	sem_post(&thread_top_reload);
	return NULL;
}

void intHandler(int dummy) {
	printf("\nQuitting Gracefully...\n");
	RUN = 0;
	shutdown(listen_fd, SHUT_RDWR);
}

// Handle thread management and cleanup
void* updateThreads(void* arg){
	while(RUN){
		sem_wait(&thread_top_reload);
		sem_wait(&thread_del_queue);
		for (int i=0; i<QUEUE_SIZE; i++){
			if (DEL_QUEUE[i]==0) break;
			for (int j=0;j<QUEUE_SIZE; j++){
				if (DEL_QUEUE[i]==THREADS[j][0]){
					pthread_join(DEL_QUEUE[i], NULL);
					shutdown(THREADS[j][1],SHUT_RDWR);
					close(THREADS[j][1]);
					DEL_QUEUE[i]=0;
					THREADS[j][0]=0;
					THREADS[j][1]=0;
					break;
				}
			}
		}
		DEL_QUEQE_TOP=0;
		sem_post(&thread_del_queue);
		for (THREADS_TOP=0;THREADS_TOP<QUEUE_SIZE; THREADS_TOP++){
			if (THREADS[THREADS_TOP][0]==0) break;
		}
		if (THREADS_TOP==QUEUE_SIZE) THREADS_TOP=-1;
		sem_post(&thread_top_fresh);
	}
	for (int i=0; i<QUEUE_SIZE; i++){
		if (THREADS[i][0]!=0){
			shutdown(THREADS[i][1],SHUT_RDWR);
			pthread_join(THREADS[i][0],NULL);
			close(THREADS[i][1]);
		}
	}
	return NULL;
}

// Handle binding to port and setting up listen and master threads
int main(int argc, char** argv)
{
	signal(SIGINT, intHandler);
	sem_init(&thread_top_fresh, 0, 1);
	sem_init(&thread_top_reload, 0, 0);
	sem_init(&thread_del_queue, 0, 1);
	listen_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (listen_fd == -1) {
		perror("Socket Creation Failed");
		exit(EXIT_FAILURE);
	}
        struct sockaddr_in server_addr = {
		.sin_family = AF_INET,
		.sin_port = htons(SERVER_PORT),
		.sin_addr = htonl(INADDR_ANY),
		.sin_zero = {0}
	};
	if (bind(listen_fd, (const struct sockaddr *)&server_addr, sizeof(server_addr))<0){
		perror("Socket Binding Failed");
		exit(EXIT_FAILURE);
	}
	if (listen(listen_fd, QUEUE_SIZE)<0){
		perror("Socket Listening Failed");
		exit(EXIT_FAILURE);
	}
	pthread_t mthread;
	if (pthread_create(&mthread, NULL, *updateThreads, NULL)!=0){
		perror("Master Thread Creation Failed");
		exit(EXIT_FAILURE);
	}
	while(RUN){
		int conn_fd = accept(listen_fd, NULL, NULL);
		if (conn_fd<0){
			if (RUN) perror("Socket Accepting Failed");
			continue;
		}
		int *arg = malloc(sizeof(*arg));
		*arg = conn_fd;
		pthread_t thread;
		if (pthread_create(&thread, NULL, &handle, arg)!=0){
			free(arg);
			perror("Thread Creation Failed");
		}
		sem_wait(&thread_top_fresh);
		THREADS[THREADS_TOP][0]=thread;
		THREADS[THREADS_TOP][1]=conn_fd;
		if(sem_post(&thread_top_reload)<0){
			perror("Semaphore Error");
		}
		int test = 0;
		sem_getvalue(&thread_top_reload, &test);
	}
	close(listen_fd);
	sem_post(&thread_top_reload);
	pthread_join(mthread, NULL);
	return EXIT_SUCCESS;
}
