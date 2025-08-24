#include <netinet/in.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdint.h>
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
	listen_fd = ipv4listen(SERVER_PORT, QUEUE_SIZE);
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
