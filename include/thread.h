#ifndef thread_h
#define thread_h
#include <pthread.h>

extern int RUN;
void* updateThreads(void* arg);
void markForDeletion(pthread_t id);
void addThread(pthread_t id, int sock);
pthread_t initThreadManager(void);
void closeThreadManager(pthread_t id);

#endif
