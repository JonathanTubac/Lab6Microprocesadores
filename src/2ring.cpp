#include <pthread.h>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>
#include "../include/timing.hpp"

constexpr std::size_t Q = 8;

struct Ring {
    int buf[Q];
    std::size_t head=0, tail=0, count=0;
    pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t  not_full  = PTHREAD_COND_INITIALIZER;
    pthread_cond_t  not_empty = PTHREAD_COND_INITIALIZER;
    bool stop=false;
};

void ring_push(Ring* r, int v){
    pthread_mutex_lock(&r->m);
    while(r->count==Q && !r->stop) pthread_cond_wait(&r->not_full,&r->m);
    if(!r->stop){
        r->buf[r->head]=v;
        r->head=(r->head+1)%Q;
        r->count++;
        pthread_cond_signal(&r->not_empty);
    }
    pthread_mutex_unlock(&r->m);
}

bool ring_pop(Ring* r, int* out){
    pthread_mutex_lock(&r->m);
    while(r->count==0 && !r->stop) pthread_cond_wait(&r->not_empty,&r->m);
    if(r->count==0 && r->stop){
        pthread_mutex_unlock(&r->m);
        return false;
    }
    *out=r->buf[r->tail];
    r->tail=(r->tail+1)%Q;
    r->count--;
    pthread_cond_signal(&r->not_full);
    pthread_mutex_unlock(&r->m);
    return true;
}

void* producer(void* p){
    Ring* r = static_cast<Ring*>(p);
    for(int i=0;i<20;i++){
        ring_push(r, i);
        usleep(10000);
    }
    pthread_mutex_lock(&r->m);
    r->stop=true;
    pthread_cond_broadcast(&r->not_empty);
    pthread_mutex_unlock(&r->m);
    return nullptr;
}

void* consumer(void* p){
    Ring* r = static_cast<Ring*>(p);
    int v;
    while(ring_pop(r,&v)){
        usleep(15000);
    }
    return nullptr;
}

int main(){
    Ring r;
    pthread_t prod, cons;

    double start = now_s();
    pthread_create(&prod,nullptr,producer,&r);
    pthread_create(&cons,nullptr,consumer,&r);
    pthread_join(prod,nullptr);
    pthread_join(cons,nullptr);
    double end = now_s();

    printf("Tiempo total productor/consumidor: %.6f s\n", end-start);
    return 0;
}
