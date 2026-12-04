#pragma once
#include <stdbool.h>
#include <stdatomic.h>
#include "atomic.h"
#include "futex.h"

enum{
    MUTEX_UNLOCKED = 0,
    MUTEX_LOCKED = 1,
    MUTEX_SLEEPING = 2,
};

typedef struct{
    atomic_int state;
} mutex_t;

static inline void mutex_init(mutex_t *mutex){
    atomic_init(&mutex->state, MUTEX_UNLOCKED);
}

static bool mutex_trylock(mutex_t *mutex){
    // 先看是否有所可以用
    int state = load(&mutex->state, relaxed);
    if(state & MUTEX_LOCKED){
        return false;
    }

    // 搶鎖
    state = fetch_or(&mutex->state, MUTEX_LOCKED, relaxed);
    // 舊狀態已經有 LOCKED → 剛剛偷看完到現在，被別人先搶走了，放棄
    if(state & MUTEX_LOCKED){
        return false;
    }

    // 搶到 lock，保證我 critical section 的讀寫不會被提前到搶到鎖之前
    thread_fence(&mutex->state, acquire);
    return true;
}

static inline void mutex_lock(mutex_t *mutex){
#define MUTEX_SPINS 128
    // 先嘗試 spinlock * 128，減少進入 kernel 次數
    for(int i = 0; i < MUTEX_SPINS; i++){
        if(mutex_trylock(mutex)){
            return;
        }
        spin_hint();
    }

    // 先將 mutex->state 設定成 LOCKED | SLEEPING，嘗試搶鎖，state 為舊狀態
    int state = exchange(&mutex->state, MUTEX_LOCKED | MUTEX_SLEEPING, relaxed);
    // 當 state 為 UNLOCKED，表示我搶到鎖了，可以離開while
    while(state & MUTEX_LOCKED){
        // 如果共用的 mutex->state 狀態為 3(MUTEX_LOCKED | MUTEX_SLEEPING)，先進 kernel 睡覺了，等 signal
        futex_wait(&mutex->state, MUTEX_LOCKED | MUTEX_SLEEPING);
        // 睡醒後，先把 mutex->state 設成 3，state 為舊狀態
        state = exchange(&mutex->state, MUTEX_LOCKED | MUTEX_SLEEPING, relaxed);
    }

    thread_fence(&mutex->state, acquire);
}

static inline void mutex_unlock(mutex_t *mutex){
    // 把鎖放掉（設成 0），順便拿回放掉前的狀態看一下
    int state = exchange(&mutex->state, MUTEX_UNLOCKED, release);

    // 如果之前有人在睡覺，叫醒他們
    // 舊狀態(mutex->state) 只有 LOCKED → 沒人來搶，不用叫人起床，也不用進 kernel
    if(state & MUTEX_SLEEPING){
        futex_wake(&mutex->state, 1);
    }
}