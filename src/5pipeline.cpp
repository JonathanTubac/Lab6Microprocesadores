#include <pthread.h>
#include <cstdio>
#include "../include/timing.hpp"

constexpr int TICKS = 1000;
static pthread_barrier_t barrier;
static pthread_once_t once_flag = PTHREAD_ONCE_INIT;

static void init_shared(){
    printf("Inicialización única de recursos compartidos.\n");
}

void* stage(void* p){
    long id=(long)p;
    pthread_once(&once_flag, init_shared);
    for(int t=0;t<TICKS;t++){
        if(t % 200 == 0) printf("Etapa %ld en tick %d\n", id, t);
        pthread_barrier_wait(&barrier);
    }
    return nullptr;
}

int main(){
    pthread_t h1,h2,h3;
    pthread_barrier_init(&barrier, NULL, 3);

    double start = now_s();
    pthread_create(&h1,0,stage,(void*)1);
    pthread_create(&h2,0,stage,(void*)2);
    pthread_create(&h3,0,stage,(void*)3);
    pthread_join(h1,0);
    pthread_join(h2,0);
    pthread_join(h3,0);
    double end = now_s();

    pthread_barrier_destroy(&barrier);
    printf("Tiempo total pipeline: %.6f s\n", end-start);
    return 0;
}