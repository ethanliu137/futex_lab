#include "cond.h"
#include "mutex.h"
#include <pthread.h>
#include <stdbool.h>
#include <stdlib.h>

struct clock{
    mutex_t mutex;
    cond_t cond;
    int ticks;
};

struct node{
    struct clock *clock;
    struct node *parent;
    mutex_t mutex;
    cond_t cond;
    bool ready;
};

/* ----- clock ----- */
static void clock_init(struct clock *clk){
    mutex_init(&clk->mutex);
    cond_init(&clk->cond);
    clk->ticks = 0;
}

// 等到時鐘走到 target
static bool clock_wait(struct clock *clk, int ticks){
    mutex_lock(&clk->mutex);
    // 沒被 stop、而且時間還沒到 → 睡
    while(clk->ticks >= 0 && clk->ticks < ticks){
        cond_wait(&clk->cond, &clk->mutex);
    }
    bool ret = clk->ticks >= ticks; // 時間到 → true；被 stop（-1）→ false
    mutex_unlock(&clk->mutex);
    return ret;
}

static void clock_tick(struct clock *clk){
    mutex_lock(&clk->mutex);
    if(clk->ticks >= 0) clk->ticks++;
    cond_broadcast(&clk->cond);
    mutex_unlock(&clk->mutex);
}

static void clock_stop(struct clock *clk){
    mutex_lock(&clk->mutex);
    clk->ticks = -1; // 設下停止記號 -1，叫醒所有人讓他們收工
    cond_broadcast(&clk->cond);
    mutex_unlock(&clk->mutex);
}

/* ----- node ----- */
static void node_init(struct node *node, struct clock *clk, struct node *parent){
    clock_init(clk);
    mutex_init(&node->mutex);
    cond_init(&node->cond);
    node->parent = parent;
    node->clock = clk;
    node->ready = true;
}

// 等這個 node 進位，並把訊號用掉
static void node_wait(struct node *node){
    mutex_lock(&node->mutex);
    while(!node->ready){
        cond_wait(&node->cond, &node->mutex);
    }
    node->ready = false;
    mutex_unlock(&node->mutex);
}

// 在自己的 node 上發訊號：我進位了
static void node_signal(struct node *node){
    mutex_lock(&node->mutex);
    node->ready = true;
    cond_broadcast(&node->cond);
    mutex_unlock(&node->mutex);
}

static void *node_thread(void *arg){
    struct node *self = arg;
    // 這個 thread 負責的 bit，一開始是 0
    bool bit = false;

    // 每一圈是一輪：先等時鐘走到第 i 格；被 clock_stop 就回傳 false，跳出迴圈
    for(int i = 1; clock_wait(self->clock, i); i++){
        if(self->parent) node_wait(self->parent); // 有 parent 就要等 parent 進位過來才能翻（node[0] 沒 parent，不用等）

        if(bit) node_signal(self); // bit 是 1 → 翻成 0 要進位，叫醒 child
        else clock_tick(self->clock); // bit 是 0 → 翻成 1 不用進位，這次 +1 完成，讓時鐘前進

        bit = !bit;
    }

    node_signal(self); // 收工前再叫一次 child，避免它卡在 node_wait
    return NULL;
}

int main(void){
    struct clock clock;
    clock_init(&clock);

#define N_NODES 16
    struct node node[N_NODES];
    node_init(&node[0], &clock, NULL);
    for(int i = 1; i < N_NODES; i++){
        node_init(&node[i], &clock, &node[i-1]);
    }

    pthread_t threads[N_NODES];
    for(int i = 0; i < N_NODES; i++){
        if(pthread_create(&threads[i], NULL, node_thread, &node[i]) != 0){
            return EXIT_FAILURE;
        }
    }

    clock_tick(&clock);
    clock_wait(&clock, 1 << N_NODES);
    clock_stop(&clock);

    for(int i = 0; i < N_NODES; i++){
        if(pthread_join(threads[i], NULL) != 0){
            return EXIT_FAILURE;
        }
    }

    return EXIT_SUCCESS;
}