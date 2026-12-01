#pragma once
#include <stdatomic.h>

#define load(obj, order) atomic_load_explicit(obj, memory_order_##order)
#define fetch_or(obj, lock, order) atomic_fetch_or_explicit(obj, lock, memory_order_##order)
#define thread_fence(obj, order) atomic_thread_fence(memory_order_##order)
#define exchange(obj, lock, order) atomic_exchange_explicit(obj, lock, memory_order_##order)