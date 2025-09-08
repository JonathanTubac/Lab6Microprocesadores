#include <pthread.h>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <atomic>
#include "../include/timing.hpp"

constexpr size_t Q = 1024;
struct Ring {
    int buf[Q];
    size_t head=0, tail=0, count=0;
    pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t not_full  = PTHREAD_COND_INITIALIZER;
    pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER;
    bool stop=false;
};

void ring_push(Ring* r, int v) {
    pthread_mutex_lock(&r->m);
    while(r->count==Q && !r->stop) pthread_cond_wait(&r->not_full,&r->m);
    if(!r->stop) {
        r->buf[r->head]=v; r->head=(r->head+1)%Q; r->count++;
        pthread_cond_signal(&r->not_empty);
    }
    pthread_mutex_unlock(&r->m);
}

bool ring_pop(Ring* r, int* out) {
    pthread_mutex_lock(&r->m);
    while(r->count==0 && !r->stop) pthread_cond_wait(&r->not_empty,&r->m);
    if(r->count==0 && r->stop){ pthread_mutex_unlock(&r->m); return false; }
    *out = r->buf[r->tail]; r->tail=(r->tail+1)%Q; r->count--;
    pthread_cond_signal(&r->not_full);
    pthread_mutex_unlock(&r->m);
    return true;
}

struct ProdArgs { Ring* r; int id; int n; };
struct ConsArgs { Ring* r; std::atomic<long>* consumed; };

void* prod(void* p){
    auto* a = static_cast<ProdArgs*>(p);
    for(int i=0;i<a->n;i++) ring_push(a->r,(a->id<<20)|i);
    return nullptr;
}

void* cons(void* p){
    auto* a = static_cast<ConsArgs*>(p);
    int v;
    while(ring_pop(a->r,&v)) a->consumed->fetch_add(1);
    return nullptr;
}

int main(int argc,char** argv){
    int P=(argc>1)?atoi(argv[1]):1;
    int C=(argc>2)?atoi(argv[2]):1;
    int N=(argc>3)?atoi(argv[3]):100000;
    Ring r; std::atomic<long> consumed{0};
    std::vector<pthread_t> tp(P),tc(C);

    double t0=now_s();
    for(int i=0;i<P;i++){
        auto* a=new ProdArgs{&r,i,N};
        pthread_create(&tp[i],nullptr,prod,a);
    }
    for(int i=0;i<C;i++){
        auto* a=new ConsArgs{&r,&consumed};
        pthread_create(&tc[i],nullptr,cons,a);
    }
    for(int i=0;i<P;i++) pthread_join(tp[i],nullptr);

    pthread_mutex_lock(&r.m); r.stop=true; pthread_cond_broadcast(&r.not_empty); pthread_mutex_unlock(&r.m);

    for(int i=0;i<C;i++) pthread_join(tc[i],nullptr);
    double t1=now_s();

    long expected=(long)P*N;
    double dt=t1-t0;
    double thr=consumed.load()/dt;

    printf("P=%d C=%d N=%d produced=%ld consumed=%ld ok=%s time=%.6f s throughput=%.0f ops/s\n",
           P,C,N,(long)expected,consumed.load(),(consumed.load()==expected?"yes":"no"),dt,thr);
    return 0;
}
