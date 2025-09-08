#include <pthread.h>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "../include/timing.hpp"

struct Args {
    long iters;
    long* global;
    pthread_mutex_t* mtx;
};

void* worker_naive(void* p) {
    auto* a = static_cast<Args*>(p);
    for(long i=0; i<a->iters; i++){
        (*a->global)++; // RACE intencional
    }
    return nullptr;
}

void* worker_mutex(void* p) {
    auto* a = static_cast<Args*>(p);
    for(long i=0; i<a->iters; i++){
        pthread_mutex_lock(a->mtx);
        (*a->global)++;
        pthread_mutex_unlock(a->mtx);
    }
    return nullptr;
}

int main(int argc, char** argv){
    int T  = (argc>1)? std::atoi(argv[1]) : 4;
    long it = (argc>2)? std::atol(argv[2]) : 1000000;

    // Versión Naive
    {
        long global = 0;
        pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;
        std::vector<pthread_t> th(T);
        Args a{it, &global, &mtx};

        double start = now_s();
        for(int i=0; i<T; i++) pthread_create(&th[i], nullptr, worker_naive, &a);
        for(int i=0; i<T; i++) pthread_join(th[i], nullptr);
        double end = now_s();

        std::printf("NAIVE total=%ld (esperado=%ld) Tiempo=%.6f s\n",
            global, (long)T*it, end-start);
    }

    // Versión Mutex
    {
        long global = 0;
        pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;
        std::vector<pthread_t> th(T);
        Args a{it, &global, &mtx};

        double start = now_s();
        for(int i=0; i<T; i++) pthread_create(&th[i], nullptr, worker_mutex, &a);
        for(int i=0; i<T; i++) pthread_join(th[i], nullptr);
        double end = now_s();

        std::printf("MUTEX total=%ld (esperado=%ld) Tiempo=%.6f s\n",
            global, (long)T*it, end-start);
    }

    return 0;
}
