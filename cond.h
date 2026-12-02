#pragma once
#include <stdatomic.h>
#include "atomic.h"
#include "futex.h"
#include "mutex.h"

typedef  struct{
    atomic_int seq;
}cond_t;

static inline void init_cond(cond_t *cond){
    atomic_init(&cond->seq, 0);
}

static inline void cond_wait(cond_t *cond, mutex_t *mutex){
    // 記下目前版本號，之後用來判斷有沒有人 signal 過
    int seq = load(&cond->seq, relaxed);
    // 放開鎖，讓別人能進來改條件、發 signal
    mutex_unlock(mutex);

#define COND_SPIN 128
    for(int i = 0; i < COND_SPIN; i++){
        // seq 變了 → 有人 signal 過，拿回鎖直接返回
        if(load(&cond->seq, relaxed) != seq){
            mutex_lock(mutex);
            return;
        }

        spin_hint();
    }

    // 等不到就睡；kernel 會確認 seq 沒變才睡，避免 lost wakeup
    futex_wait(&cond->seq, seq);
    // 醒來重新拿鎖，返回時要持有鎖
    mutex_lock(mutex);
    fetch_or(&mutex->state, MUTEX_SLEEPING, relaxed);
}

static inline void cond_broadcast(cond_t *cond){
    fetch_add(&cond->seq, 1, relaxed);
    futex_wake(&cond->seq, INT_MAX);
}