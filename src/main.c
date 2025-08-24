#include <netinet/in.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdint.h>
#include <string.h>
#include <pthread.h>
#include <utility.h>
#include <mc.h>
#include <logger.h>
#include <network.h>
#include <thread.h>

#define SERVER_PORT 8080
#define QUEUE_SIZE 10

int RUN=1;
int listen_fd;

int LOG_SEV = LOG_SEV_TRACE;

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
			char* str;
			IFTRACE{
				str = buf2string(buffer, len);
				TRACE("\n%s",str);
				free(str);
			}
			int status = getHandshakeServer(buffer, &str);
			if (status==0){
				DEBUG("Server: %s", str);
				free(str);
				char testserver[] = "mc.hlr.moe";
				char port[] = "25565";
				sfd = server2socket(testserver, port);
				if (sfd > 0) {
					uplink = 1;
					int *args = malloc(sizeof(int)*2);
					args[0]=conn_fd;
					args[1]=sfd;
					pthread_create(&ferrythread, NULL, &ferry, args);
				} else {
					break;
				}
			} else {
				switch (status) {
					case -1:
						DEBUG("Message Length not valid");
						break;
					case -2:
						DEBUG("Message not Handshake");
						break;
					case -3:
						DEBUG("MC Protocol not valid");
						break;
					case -4:
						DEBUG("Server string length not valid");
						break;
				}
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
	markForDeletion(pthread_self());
	return NULL;
}

void intHandler(int dummy) {
	(void) dummy;
	printf("\nQuitting Gracefully...\n");
	RUN = 0;
	shutdown(listen_fd, SHUT_RDWR);
}

// Handle binding to port and setting up listen and master threads
int main(int argc, char** argv)
{
	(void) argc;
	(void) argv;
	signal(SIGINT, intHandler);
	listen_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (listen_fd == -1) {
		perror("Socket Creation Failed");
		exit(EXIT_FAILURE);
	}
        struct sockaddr_in server_addr = {
		.sin_family = AF_INET,
		.sin_port = htons(SERVER_PORT),
		.sin_addr = {htonl(INADDR_ANY)},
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
	pthread_t mthread = initThreadManager();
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
		addThread(thread, conn_fd);
	}
	close(listen_fd);
	closeThreadManager(mthread);
	return EXIT_SUCCESS;
}
