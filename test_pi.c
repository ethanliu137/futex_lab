#include "pi_mutex.h"

// 測試程式碼，確認 pi_mutex 的功能正確性
struct ctx{
    pi_mutex_t *mutex; // 共用的鎖
    atomic_bool l_locked;
    long long h_acquired;
    long long m_finished;
};

static void *thread_low(void *arg){
    struct ctx *ctx = (struct ctx *)arg;

    mutex_lock(&ctx->mutex);
    atomic_store_explicit(&ctx->l_locked, true, memory_order_release);
    sleep(1);
    mutex_unlock(&ctx->mutex);

    return NULL;
}

static atomic_bool thread_stop = false;
static void *thread_mid(void *arg){
    struct ctx *ctx = (struct ctx *)arg;
    while(!load(&thread_stop, relaxed));

    return NULL;
}

static void *thread_high(void *arg){
    struct ctx *ctx = (struct ctx *)arg;

    mutex_lock(&ctx->mutex);
    if (load(&thread_stop, relaxed) == false)
        printf("h");
    mutex_unlock(&ctx->mutex);

    return NULL;
}