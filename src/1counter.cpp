#include <pthread.h>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <atomic>
#include <string>
#include "../include/timing.hpp"

struct Args {
    long iters;
    long* global;
    pthread_mutex_t* mtx;
};

void* worker_naive(void* p) {
    auto* a = static_cast<Args*>(p);
    for (long i = 0; i < a->iters; i++) {
        (*a->global)++; // RACE
    }
    return nullptr;
}

void* worker_mutex(void* p) {
    auto* a = static_cast<Args*>(p);
    for (long i = 0; i < a->iters; i++) {
        pthread_mutex_lock(a->mtx);
        (*a->global)++;
        pthread_mutex_unlock(a->mtx);
    }
    return nullptr;
}

struct ShardArgs { long iters; long* shard; };
void* worker_shard(void* p) {
    auto* a = static_cast<ShardArgs*>(p);
    long local = 0;
    for (long i = 0; i < a->iters; i++) local++;
    *a->shard = local;
    return nullptr;
}

struct AtomicArgs { long iters; std::atomic<long>* g; };
void* worker_atomic(void* p) {
    auto* a = static_cast<AtomicArgs*>(p);
    for (long i = 0; i < a->iters; i++) a->g->fetch_add(1, std::memory_order_relaxed);
    return nullptr;
}

int main(int argc, char** argv) {
    int  T  = (argc > 1) ? std::atoi(argv[1]) : 4;
    long it = (argc > 2) ? std::atol(argv[2]) : 1000000;
    std::string mode = (argc > 3) ? argv[3] : "naive";

    double t0 = now_s();
    long expected = (long)T * it;
    long total = 0;

    if (mode == "naive" || mode == "mutex") {
        total = 0;
        pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;
        std::vector<pthread_t> th(T);
        Args a{it, &total, &mtx};
        for (int i = 0; i < T; i++)
            pthread_create(&th[i], nullptr, mode=="naive"?worker_naive:worker_mutex, &a);
        for (int i = 0; i < T; i++) pthread_join(th[i], nullptr);
        pthread_mutex_destroy(&mtx);
    }
    else if (mode == "sharded") {
        std::vector<pthread_t> th(T);
        std::vector<long> shards(T, 0);
        for (int i = 0; i < T; i++) {
            ShardArgs* a = new ShardArgs{it, &shards[i]};
            pthread_create(&th[i], nullptr, worker_shard, a);
        }
        for (int i = 0; i < T; i++) pthread_join(th[i], nullptr);
        for (long v : shards) total += v;
    }
    else if (mode == "atomic") {
        std::atomic<long> global{0};
        std::vector<pthread_t> th(T);
        AtomicArgs a{it, &global};
        for (int i = 0; i < T; i++) pthread_create(&th[i], nullptr, worker_atomic, &a);
        for (int i = 0; i < T; i++) pthread_join(th[i], nullptr);
        total = global.load();
    }
    else {
        std::fprintf(stderr, "Modo no reconocido\n");
        return 1;
    }

    double t1 = now_s();
    double dt = t1 - t0;
    double thr = total / dt;

    std::printf("mode=%s T=%d it=%ld total=%ld expected=%ld time=%.6f s throughput=%.0f ops/s\n",
                mode.c_str(), T, it, total, expected, dt, thr);
    return 0;
}
