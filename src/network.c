#include <logger.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <errno.h>
#include <string.h>
#include <netdb.h>
#include <unistd.h>
#include <thread.h>
#include <utility.h>
#include <network.h>
#include <mc.h>

int server2socket(char* server, char* port){
	int sfd;
	struct addrinfo hints = {
		.ai_family = AF_UNSPEC,
		.ai_socktype = SOCK_STREAM,
		.ai_flags = 0,
		.ai_protocol = 0
	};
	struct addrinfo *result, *rp;
	if (getaddrinfo(server, port, &hints, &result)!=0){
		ERROR("Lookup error: %d [%s]", errno, strerror(errno));
		return -1;
	}
	for (rp = result; rp != NULL; rp = rp->ai_next){
		sfd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
		if (sfd==-1) continue;
		IFDEBUG {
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
			DEBUG("Address: %s", ip);
		}
		uint32_t userTimeout = 5000;
		setsockopt(sfd, IPPROTO_TCP, TCP_USER_TIMEOUT, &userTimeout, sizeof(userTimeout));
		if (connect(sfd, rp->ai_addr, rp->ai_addrlen) != -1){
			uint32_t userTimeout = 0;
			setsockopt(sfd, IPPROTO_TCP, TCP_USER_TIMEOUT, &userTimeout, sizeof(userTimeout));
			DEBUG("Connection acheived");
			break;
		} else {
			WARN("Could not connect: %d [%s]", errno, strerror(errno));
		}
		close(sfd);
	}
	freeaddrinfo(result);
	if (rp == NULL){
		ERROR("Could not connect to any IP for server");
		return -2;
	}
	return sfd;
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
				char testserver[] = "buildtheearth.net";
				char port[] = "25565";
				sfd = server2socket(testserver, port);
				DEBUG("connected to server?");
				if (sfd > 0) {
					DEBUG("connected to server");
					uplink = 1;
					int *args = malloc(sizeof(int)*2);
					args[0]=conn_fd;
					args[1]=sfd;
					if (pthread_create(&ferrythread, NULL, &ferry, args)!=0){
						free(args);
						break;
					};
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
		DEBUG("run: %d", RUN);
	}
	if (uplink){
		shutdown(sfd, SHUT_RDWR);
		DEBUG("waiting for uplink close");
		pthread_join(ferrythread, NULL);
		DEBUG("waiting for uplink close ended");
		close(sfd);
	}
	DEBUG("Marking for deletion");
	markForDeletion(pthread_self());
	return NULL;
}

int ipv4listen(int port, int queue_size){
	int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (listen_fd == -1) {
		FATAL("Socket Creation Failed");
		exit(EXIT_FAILURE);
	}
        struct sockaddr_in server_addr = {
		.sin_family = AF_INET,
		.sin_port = htons(port),
		.sin_addr = {htonl(INADDR_ANY)},
		.sin_zero = {0}
	};
	if (bind(listen_fd, (const struct sockaddr *)&server_addr, sizeof(server_addr))<0){
		FATAL("Socket Binding Failed");
		exit(EXIT_FAILURE);
	}
	if (listen(listen_fd, queue_size)<0){
		FATAL("Socket Listening Failed");
		exit(EXIT_FAILURE);
	}
	return listen_fd;
}

int listen2accept(int sock){
	int conn_fd = accept(sock, NULL, NULL);
	if (conn_fd<0){
		if (RUN) ERROR("Socket Accepting Failed");
		return -1;
	}
	return conn_fd;
}
