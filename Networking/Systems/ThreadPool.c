#include "ThreadPool.h"

#include <stdlib.h>
#include <stdio.h>


void *genericThreadFunc(void *arg);

void addWork(ThreadPool *threadPool, ThreadJob *threadJob);

ThreadPool *threadPoolConstructor(int numThreads) {
    ThreadPool *threadPool = malloc(sizeof(ThreadPool));
    threadPool->numThreads = numThreads;
    threadPool->active = 1;
    threadPool->work = queue_constructor();

    threadPool->lock = (pthread_mutex_t) PTHREAD_MUTEX_INITIALIZER;
    threadPool->signal = (pthread_cond_t) PTHREAD_COND_INITIALIZER;
    pthread_mutex_lock(&(threadPool->lock));
    threadPool->pool = malloc(sizeof(pthread_t[numThreads]));

    //create a thread for all requested threads
    for (int i = 0; i < numThreads; i++) {
        pthread_create(&(threadPool->pool[i]), NULL, genericThreadFunc, threadPool);
    }

    pthread_mutex_unlock(&(threadPool->lock));
    threadPool->addWork = addWork;
    return threadPool;
}

ThreadJob *threadJobConstructor(void *(*job)(void *args), void *arg) {

    ThreadJob *threadJob = malloc(sizeof *threadJob);
    if (threadJob == NULL) {
        return NULL;
    }
    threadJob->job = job;
    threadJob->arg = arg;
    return threadJob;
}

void threadJobDestructor(ThreadJob *threadJob) {
    free(threadJob);
}

void threadPoolDestructor(ThreadPool *threadPool) {

    if (threadPool == NULL) {
        return;
    }

    pthread_mutex_lock(&threadPool->lock);
    threadPool->active = 0;
    pthread_cond_broadcast(&threadPool->signal);
    pthread_mutex_unlock(&threadPool->lock);

    for (int i = 0; i < threadPool->numThreads; i++) {
        pthread_join(threadPool->pool[i], NULL);
    }

    free(threadPool->pool);
    queue_destructor(&threadPool->work);
    pthread_cond_destroy(&threadPool->signal);
    pthread_mutex_destroy(&threadPool->lock);
    free(threadPool);
}


void *genericThreadFunc(void *arg) {
    ThreadPool *threadPool = (ThreadPool *) arg;

    while (1) {
        //Lock the work queue
        pthread_mutex_lock(&threadPool->lock);
        while (threadPool->work.list.length == 0 && threadPool->active) {
            pthread_cond_wait(&threadPool->signal, &threadPool->lock);
        }

        if (threadPool->work.list.length == 0 && !threadPool->active) {
            pthread_mutex_unlock(&threadPool->lock);
            break;
        }

        // The queue stores a copy of the pointer, not a copy of the job.
        ThreadJob *threadJob = *(ThreadJob **)threadPool->work.peek(&threadPool->work);

        threadPool->work.pop(&threadPool->work);
        pthread_mutex_unlock(&threadPool->lock);

        //exec job
        if (threadJob->job) {
            threadJob->job(threadJob->arg);
        }
        threadJobDestructor(threadJob);
    }

    return NULL;
}


void addWork(ThreadPool *threadPool, ThreadJob *threadJob) {
    pthread_mutex_lock(&(threadPool->lock));
    threadPool->work.push(&threadPool->work, &threadJob, sizeof(threadJob));
    pthread_cond_signal(&threadPool->signal);
    pthread_mutex_unlock(&threadPool->lock);
}
