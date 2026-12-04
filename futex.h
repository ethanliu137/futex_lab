#pragma once
#include <limits.h>
#include <stdint.h>
#include <linux/futex.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <stdatomic.h>

static inline void futex_wait(atomic_int *addr, int val){
    syscall(SYS_futex, addr, FUTEX_WAIT_PRIVATE, val, NULL, NULL, 0);
}

static inline void futex_wake(atomic_int *addr, int n){
    syscall(SYS_futex, addr, FUTEX_WAKE_PRIVATE, n, NULL, NULL, 0);
}

static inline void futex_requeue(atomic_int *addr, int limit, atomic_int *other){
    syscall(SYS_futex, addr, FUTEX_REQUEUE_PRIVATE, limit, (uintptr_t)INT_MAX, other, 0);
}

static inline long futex_lock_pi(atomic_uint *addr, atomic_uint *owner){
    return syscall(SYS_futex, addr, FUTEX_LOCK_PI_PRIVATE, 0, NULL, owner, 0);
}

static inline long futex_unlock_pi(atomic_uint *addr){
    return syscall(SYS_futex, addr, FUTEX_UNLOCK_PI_PRIVATE, 0, NULL, NULL, 0);
}