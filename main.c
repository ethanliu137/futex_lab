#include "cond.h"
#include "mutex.h"
#include <stdbool.h>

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
    bool rewady;
};

int main(void){
    
}