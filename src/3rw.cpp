#include <pthread.h>
#include <vector>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include "../include/timing.hpp"

constexpr int NBUCKET=1024;
struct Node{ int k,v; Node* next; };

struct MapRW{ Node* b[NBUCKET]{}; pthread_rwlock_t rw=PTHREAD_RWLOCK_INITIALIZER; };
struct MapM { Node* b[NBUCKET]{}; pthread_mutex_t m =PTHREAD_MUTEX_INITIALIZER; };

static int h(int k){ return (k*2654435761u)&(NBUCKET-1); }

int map_get_rw(MapRW* m,int k){
    pthread_rwlock_rdlock(&m->rw);
    Node* n=m->b[h(k)];
    while(n && n->k!=k) n=n->next;
    int v=n? n->v:-1;
    pthread_rwlock_unlock(&m->rw);
    return v;
}
void map_put_rw(MapRW* m,int k,int v){
    pthread_rwlock_wrlock(&m->rw);
    int idx=h(k); Node* n=m->b[idx];
    while(n && n->k!=k) n=n->next;
    if(n) n->v=v; else { n=new Node{k,v,m->b[idx]}; m->b[idx]=n; }
    pthread_rwlock_unlock(&m->rw);
}
int map_get_m(MapM* m,int k){
    pthread_mutex_lock(&m->m);
    Node* n=m->b[h(k)];
    while(n && n->k!=k) n=n->next;
    int v=n? n->v:-1;
    pthread_mutex_unlock(&m->m);
    return v;
}
void map_put_m(MapM* m,int k,int v){
    pthread_mutex_lock(&m->m);
    int idx=h(k); Node* n=m->b[idx];
    while(n && n->k!=k) n=n->next;
    if(n) n->v=v; else { n=new Node{k,v,m->b[idx]}; m->b[idx]=n; }
    pthread_mutex_unlock(&m->m);
}

struct Args{ int id,ops,read_pct; bool use_rw; MapRW* mrw; MapM* mm; };
void* worker(void* p){
    auto* a=(Args*)p;
    std::mt19937 rng(1234u+a->id);
    std::uniform_int_distribution<int> K(0,100000),P(0,99);
    for(int i=0;i<a->ops;i++){
        int k=K(rng);
        if(P(rng)<a->read_pct){
            if(a->use_rw) map_get_rw(a->mrw,k); else map_get_m(a->mm,k);
        }else{
            if(a->use_rw) map_put_rw(a->mrw,k,k); else map_put_m(a->mm,k,k);
        }
    }
    return nullptr;
}

int main(int argc,char** argv){
    int T=(argc>1)?atoi(argv[1]):4;
    int ops=(argc>2)?atoi(argv[2]):200000;
    int read_pct=(argc>3)?atoi(argv[3]):90;
    std::string mode=(argc>4)?argv[4]:"rw";
    bool use_rw=(mode=="rw");

    MapRW mrw; MapM mm;
    std::vector<pthread_t> th(T);

    double t0=now_s();
    for(int i=0;i<T;i++){
        Args* a=new Args{i,ops,read_pct,use_rw,&mrw,&mm};
        pthread_create(&th[i],nullptr,worker,a);
    }
    for(int i=0;i<T;i++) pthread_join(th[i],nullptr);
    double t1=now_s();

    double dt=t1-t0;
    double total_ops=(double)T*ops;
    double thr=total_ops/dt;

    printf("mode=%s T=%d ops=%d read_pct=%d time=%.6f s throughput=%.0f ops/s\n",
           mode.c_str(),T,ops,read_pct,dt,thr);
    return 0;
}
