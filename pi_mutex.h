#pragma once
#include <stdbool.h>
#include <stdatomic.h>
#include <sys/syscall.h>
#include <unistd.h>
#include "atomic.h"
#include "futex.h"

typedef struct {
    atomic_uint owner;
} pi_mutex_t;

static inline pid_t get_tid() {
    return syscall(SYS_gettid);
}

static inline void pi_mutex_init(pi_mutex_t *mutex) {
    atomic_init(&mutex->owner, 0);
}

static bool mutex_trylock_pi(pi_mutex_t *mutex){
    pid_t zero = 0;
    pid_t tid = get_tid();

    if(comp_exchange(&mutex->owner, &zero, tid, acquire, relaxed)){
        return true;
    }

    thread_fence(&mutex->owner, acquire);

    return false;
}

static inline void mutex_lock_pi(pi_mutex_t *mutex){
#define MUTEX_SPINS 128
    // 先嘗試 spinlock * 128，減少進入 kernel 次數
    for(int i = 0; i < MUTEX_SPINS; i++){
        if(mutex_trylock_pi(mutex)){
            return;
        }
        spin_hint();
    }

    futex_lock_pi(&mutex->owner, NULL);
    thread_fence(&mutex->owner, acquire);
}

static inline void mutex_unlock_pi(pi_mutex_t *mutex){
    unsigned int expected = get_tid();

    if(comp_exchange(&mutex->owner, &expected, 0, release, relaxed)){
        return;
    }

    futex_unlock_pi(&mutex->owner);
}