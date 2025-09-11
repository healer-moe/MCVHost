#ifndef thread_h
#define thread_h
#include <pthread.h>

#define QUEUE_SIZE 1024

extern int RUN;

typedef struct thread_info {
	pthread_t thread;
	int sock;
} thread_info;
void* updateThreads(void* arg);
void markForDeletion(pthread_t id);
void addThread(void* handle(void*), int sock);
pthread_t initThreadManager(void);
void closeThreadManager(pthread_t id);

#endif
