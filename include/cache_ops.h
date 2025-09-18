#ifndef __CACHE_OPS_H__
#define __CACHE_OPS_H__

#include <stddef.h>
#include <stdint.h>

// Cache operations for DMA buffer coherency
// These are no-ops on systems without cache or with coherent DMA

#ifdef __aarch64__
// ARM64 cache operations
static inline void cache_flush_range(void* addr, size_t len) {
    // Clean D-cache by MVA to PoC
    __asm__ __volatile__ (
        "dsb sy\n"
        "1:\n"
        "dc cvac, %0\n"
        "add %0, %0, #64\n"
        "cmp %0, %1\n"
        "b.lo 1b\n"
        "dsb sy\n"
        : "+r" (addr)
        : "r" (addr + len)
        : "memory"
    );
}

static inline void cache_invalidate_range(void* addr, size_t len) {
    // Invalidate D-cache by MVA to PoC
    __asm__ __volatile__ (
        "dsb sy\n"
        "1:\n"
        "dc ivac, %0\n"
        "add %0, %0, #64\n"
        "cmp %0, %1\n"
        "b.lo 1b\n"
        "dsb sy\n"
        : "+r" (addr)
        : "r" (addr + len)
        : "memory"
    );
}
#else
// ARM32 cache operations
static inline void cache_flush_range(void* addr, size_t len) {
    // Clean D-cache by MVA
    __asm__ __volatile__ (
        "dsb\n"
        "1:\n"
        "mcr p15, 0, %0, c7, c10, 1\n" // Clean D-cache line by MVA
        "add %0, %0, #32\n"
        "cmp %0, %1\n"
        "blo 1b\n"
        "dsb\n"
        : "+r" (addr)
        : "r" (addr + len)
        : "memory"
    );
}

static inline void cache_invalidate_range(void* addr, size_t len) {
    // Invalidate D-cache by MVA
    __asm__ __volatile__ (
        "dsb\n"
        "1:\n"
        "mcr p15, 0, %0, c7, c6, 1\n" // Invalidate D-cache line by MVA
        "add %0, %0, #32\n"
        "cmp %0, %1\n"
        "blo 1b\n"
        "dsb\n"
        : "+r" (addr)
        : "r" (addr + len)
        : "memory"
    );
}
#endif

#endif // __CACHE_OPS_H__