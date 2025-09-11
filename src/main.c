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

int RUN=1;
int listen_fd;

int LOG_SEV = LOG_SEV_TRACE;

int quit_count = 0;

void intHandler(int dummy) {
	(void) dummy;
	switch (quit_count){
		case 0:
			printf("\nQuitting Gracefully...\n");
			RUN = 0;
			shutdown(listen_fd, SHUT_RDWR);
			quit_count++;
			break;
		case 1:
			printf("\nUse ^C once more to force quit.\n");
			quit_count++;
			break;
		case 2:
			exit(EXIT_FAILURE);
			break;

	}
}

int main(int argc, char** argv)
{
	(void) argc;
	(void) argv;
	signal(SIGINT, intHandler);
	listen_fd = ipv4listen(SERVER_PORT, 20);
	pthread_t mthread = initThreadManager();
	while(RUN){
		int conn_fd = listen2accept(listen_fd);
		if (conn_fd>0) addThread(&handle, conn_fd);
	}
	close(listen_fd);
	closeThreadManager(mthread);
	return EXIT_SUCCESS;
}
