#include <pthread.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <thread.h>
#include <semaphore.h>
#include <unistd.h>
#include <logger.h>

static sem_t thread_top_fresh;
static sem_t thread_top_reload;
static sem_t thread_del_queue;

unsigned long DEL_QUEUE[QUEUE_SIZE] = {0};
unsigned long THREADS[QUEUE_SIZE][2] = {0};
int THREADS_TOP = 0;
int DEL_QUEQE_TOP= 0;

void* updateThreads(void* arg){
	(void) arg;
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

void markForDeletion(pthread_t id){
	sem_wait(&thread_del_queue);
	DEL_QUEUE[DEL_QUEQE_TOP]=id;
	DEL_QUEQE_TOP++;
	sem_post(&thread_del_queue);
	sem_post(&thread_top_reload);
}

void addThread(void* handle(void*), int sock){
	int *arg = malloc(sizeof(*arg));
	*arg = sock;
	pthread_t thread;
	if (pthread_create(&thread, NULL, handle, arg)!=0){
		free(arg);
		ERROR("Thread Creation Failed");
	}
	sem_wait(&thread_top_fresh);
	THREADS[THREADS_TOP][0]=thread;
	THREADS[THREADS_TOP][1]=sock;
	if(sem_post(&thread_top_reload)<0){
		ERROR("Semaphore Error");
	}
}

pthread_t initThreadManager(void){
	sem_init(&thread_top_fresh, 0, 1);
	sem_init(&thread_top_reload, 0, 0);
	sem_init(&thread_del_queue, 0, 1);
	pthread_t mthread;
	if (pthread_create(&mthread, NULL, *updateThreads, NULL)!=0){
		FATAL("Master Thread Creation Failed");
		exit(EXIT_FAILURE);
	}
	return mthread;
}

void closeThreadManager(pthread_t id){
	sem_post(&thread_top_reload);
	pthread_join(id, NULL);
}
