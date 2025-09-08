#include <pthread.h>
#include <cstdio>
#include <string>
#include "../include/timing.hpp"

constexpr int TICKS=1000;
static pthread_barrier_t barrier;
static pthread_once_t once_flag=PTHREAD_ONCE_INIT;

static void init_shared(){ std::puts("Init compartida (pthread_once)"); }

void* stage(void* p){
    long id=(long)p;
    pthread_once(&once_flag, init_shared);
    for(int t=0;t<TICKS;t++){
        // simular trabajo
        // printf("Etapa %ld procesando tick %d\n",id,t);
        pthread_barrier_wait(&barrier);
    }
    return nullptr;
}

int main(){
    pthread_t h1,h2,h3;
    pthread_barrier_init(&barrier,NULL,3);
    double t0=now_s();
    pthread_create(&h1,0,stage,(void*)1);
    pthread_create(&h2,0,stage,(void*)2);
    pthread_create(&h3,0,stage,(void*)3);
    pthread_join(h1,0); pthread_join(h2,0); pthread_join(h3,0);
    double t1=now_s();
    pthread_barrier_destroy(&barrier);

    double dt=t1-t0;
    double thr=TICKS/dt;
    printf("pipeline ticks=%d time=%.6f s throughput=%.0f ticks/s\n",TICKS,dt,thr);
    return 0;
}
