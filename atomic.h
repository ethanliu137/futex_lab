#pragma once
#include <stdatomic.h>

#define load(obj, order) atomic_load_explicit(obj, memory_order_##order)
#define fetch_or(obj, lock, order) atomic_fetch_or_explicit(obj, lock, memory_order_##order)
#define thread_fence(obj, order) atomic_thread_fence(memory_order_##order)
#define exchange(obj, lock, order) atomic_exchange_explicit(obj, lock, memory_order_##order)
#define fetch_add(obj, lock, order) atomic_fetch_add_explicit(obj, lock, memory_order_##order)

#define comp_exchange(obj, expected, desired, order1, order2) atomic_compare_exchange_weak_explicit(obj, expected, desired, memory_order_##order1, memory_order_##order2)

// spin_hint()
#if defined(__i386__) || defined(__x86_64__)
#define spin_hint() __builtin_ia32_pause()
#elif defined(__aarch64__)
#define spin_hint() __asm__ __volatile__("isb\n")
#else
#define spin_hint() ((void) 0)
#endif

