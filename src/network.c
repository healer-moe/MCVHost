#include <logger.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <errno.h>
#include <string.h>
#include <netdb.h>
#include <unistd.h>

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
		if (connect(sfd, rp->ai_addr, rp->ai_addrlen) != -1){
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
