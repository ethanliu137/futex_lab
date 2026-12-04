#define _GNU_SOURCE      // 要放在所有 #include 最前面，cpu_set_t 才能用
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <unistd.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdlib.h>
#include "pi_mutex.h"

// 測試程式碼，確認 pi_mutex 的功能正確性
struct ctx{
    pi_mutex_t mutex; // 共用的鎖
    atomic_bool l_locked;
    atomic_llong h_acquired;
    atomic_llong m_finished;
};

static atomic_bool thread_stop = false;
static void *thread_low(void *arg){
    struct ctx *ctx = (struct ctx *)arg;

    mutex_lock_pi(&ctx->mutex);
    atomic_store_explicit(&ctx->l_locked, true, memory_order_release);
    sleep(1);
    mutex_unlock_pi(&ctx->mutex);

    return NULL;
}

static void *thread_mid(void *arg){
    struct ctx *ctx = (struct ctx *)arg;
    while(!load(&thread_stop, relaxed));

    return NULL;
}

static void *thread_high(void *arg){
    struct ctx *ctx = (struct ctx *)arg;

    mutex_lock_pi(&ctx->mutex);
    if (load(&thread_stop, relaxed) == false){
        printf("h");
        fetch_add(&ctx->h_acquired, 1, relaxed);
    }
    mutex_unlock_pi(&ctx->mutex);

    return NULL;
}

static pthread_t spawn(void *(*f)(void *), void *arg, int priority){
    pthread_attr_t attr;
    struct sched_param sp = { .sched_priority = priority };
    pthread_t thread;

    pthread_attr_init(&attr);
    pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setschedpolicy(&attr, SCHED_FIFO);
    pthread_attr_setschedparam(&attr, &sp);

    if(pthread_create(&thread, &attr, f, arg) != 0){
        perror("pthread_create");
        exit(1);
    }

    pthread_attr_destroy(&attr);
    return thread;
}

int main(void){
    struct ctx ctx;

    pi_mutex_init(&ctx.mutex);
    atomic_init(&ctx.l_locked, false);
    atomic_init(&ctx.h_acquired, 0);
    atomic_init(&ctx.m_finished, 0);

    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(0, &cpuset);
    if(sched_setaffinity(0, sizeof(cpu_set_t), &cpuset) != 0){
        prerror("sched_setaffinity failed\n");
        return 1;
    }

    struct sched_param sp = { .sched_priority = 99 };
    if (pthread_setschedparam(pthread_self(), SCHED_FIFO, &sp) != 0) {
        fprintf(stderr, "需要 sudo 執行\n");
        return 1;
    }

    pthread_t tl = spawn(thread_low, &ctx, 10);
    while(!load()(&ctx.l_locked, acquire)){
        sleep(1);
    }

    pthread_t tm = spawn(thread_mid, &ctx, 20);
    pthread_t th = spawn(thread_high, &ctx, 30);

    sleep(3);
    atomic_store_explicit(&thread_stop, true, memory_order_relaxed);

    pthread_join(tl, NULL);
    pthread_join(tm, NULL);
    pthread_join(th, NULL);

    if(atomic_load(&ctx.h_acquired) == 1){
        printf("Test passed: high-priority thread acquired the lock\n");
    } else {
        printf("Test failed: high-priority thread did not acquire the lock\n");
    }
}