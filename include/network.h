#ifndef NETWORK_H
#define NETWORK_H
int server2socket(char* server, char* port);
void* handle(void* arg);
void* ferry(void* arg);
int ipv4listen(int SERVER_PORT, int QUEUE_SIZE);
#endif
