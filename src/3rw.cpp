#include <pthread.h>
#include <vector>
#include <cstdint>
#include <cstdio>
#include "../include/timing.hpp"

constexpr int NBUCKET = 16;

struct Node{
    int k,v;
    Node* next;
};

struct Map {
    Node* b[NBUCKET]{};
    pthread_rwlock_t rw = PTHREAD_RWLOCK_INITIALIZER;
};

int map_get(Map* m, int k){
    pthread_rwlock_rdlock(&m->rw);
    int idx = k % NBUCKET;
    Node* n = m->b[idx];
    while(n){
        if(n->k==k){
            int val=n->v;
            pthread_rwlock_unlock(&m->rw);
            return val;
        }
        n=n->next;
    }
    pthread_rwlock_unlock(&m->rw);
    return -1;
}

void map_put(Map* m, int k, int v){
    pthread_rwlock_wrlock(&m->rw);
    int idx = k % NBUCKET;
    Node* n = new Node{k,v,m->b[idx]};
    m->b[idx]=n;
    pthread_rwlock_unlock(&m->rw);
}

void* reader(void* p){
    Map* m = static_cast<Map*>(p);
    for(int i=0;i<10000;i++){
        map_get(m,i%100);
    }
    return nullptr;
}

void* writer(void* p){
    Map* m = static_cast<Map*>(p);
    for(int i=0;i<1000;i++){
        map_put(m,i,i*10);
    }
    return nullptr;
}

int main(){
    Map m;
    pthread_t r1,r2,r3,w1;

    double start = now_s();
    pthread_create(&r1,nullptr,reader,&m);
    pthread_create(&r2,nullptr,reader,&m);
    pthread_create(&r3,nullptr,reader,&m);
    pthread_create(&w1,nullptr,writer,&m);
    pthread_join(r1,nullptr);
    pthread_join(r2,nullptr);
    pthread_join(r3,nullptr);
    pthread_join(w1,nullptr);
    double end = now_s();

    printf("Tiempo total lectores/escritores: %.6f s\n", end-start);
    return 0;
}
