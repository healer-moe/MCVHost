#include <pthread.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <thread.h>
#include <semaphore.h>
#include <unistd.h>
#include <logger.h>
#include <linkedlist.h>

static sem_t mutex_threads;
static sem_t mutex_del_queue;
static sem_t sem_del_queue;

static LL_list del_queue = NULL;
static LL_list threads = NULL;

void* updateThreads(void* arg){
	(void) arg;
	LL_node *temp, *iter;
	while(1){
		sem_wait(&sem_del_queue);
		sem_wait(&mutex_del_queue);
		iter = del_queue;
		while(iter!=NULL){
			thread_info* data = iter->data;
			pthread_join(data->thread, NULL);
			shutdown(data->sock, SHUT_RDWR);
			close(data->sock);
			temp=iter->next;
			LL_delete(&del_queue, iter);
			iter=temp;
		}
		if (!RUN) break;
		sem_post(&mutex_del_queue);
	}
	sem_wait(&mutex_threads);
	iter = threads;
	while(iter!=NULL){
		thread_info* data = iter->data;
		pthread_t thread = data->thread;
		int sock = data->sock;
		temp=iter->next;
		LL_delete(&threads, iter);
		iter=temp;
		shutdown(sock, SHUT_RDWR);
		close(sock);
		sem_post(&mutex_threads);
		sem_post(&mutex_del_queue);
		pthread_join(thread, NULL);
		sem_wait(&mutex_del_queue);
		sem_wait(&mutex_threads);
	}
	sem_post(&mutex_threads);
	sem_post(&mutex_del_queue);
	DEBUG("update threads finished");
	return NULL;
}

void markForDeletion(pthread_t id){
	sem_wait(&mutex_del_queue);
	sem_wait(&mutex_threads);
	if (!RUN) {
		sem_post(&mutex_threads);
		sem_post(&mutex_del_queue);
		return;
	}
	for (LL_node* iter = threads; iter!=NULL; iter=iter->next){
		if (((thread_info*)iter->data)->thread == id){
			LL_swap(&threads, &del_queue, iter);
			break;
		}
	}
	sem_post(&mutex_threads);
	sem_post(&mutex_del_queue);
	sem_post(&sem_del_queue);
	DEBUG("deletion thread finished");
}

void addThread(void* handle(void*), int sock){
	int *arg = malloc(sizeof(*arg));
	*arg = sock;
	pthread_t thread;
	if (pthread_create(&thread, NULL, handle, arg)!=0){
		free(arg);
		ERROR("Thread Creation Failed");
	}
	thread_info* data = malloc(sizeof(*data));
	data->thread = thread;
	data->sock = sock;
	sem_wait(&mutex_threads);
	LL_prepend(&threads, data);
	sem_post(&mutex_threads);
}

pthread_t initThreadManager(void){
	sem_init(&mutex_threads, 0, 1);
	sem_init(&mutex_del_queue, 0, 1);
	sem_init(&sem_del_queue, 0, 0);
	pthread_t mthread;
	if (pthread_create(&mthread, NULL, &updateThreads, NULL)!=0){
		FATAL("Master Thread Creation Failed");
		exit(EXIT_FAILURE);
	}
	return mthread;
}

void closeThreadManager(pthread_t id){
	sem_post(&sem_del_queue);
	pthread_join(id, NULL);
	LL_free(&del_queue);
	LL_free(&threads);
	sem_destroy(&mutex_del_queue);
	sem_destroy(&mutex_threads);
	sem_destroy(&sem_del_queue);
}
