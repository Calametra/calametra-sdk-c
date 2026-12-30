/*
 * Calametra System Runtime x86-64 SanCov Runtime
 *
 * Single-header C99/C11 runtime for GCC/Clang `-fsanitize-coverage=trace-pc-guard`.
 * Records unique basic-block edge hits into a bounded page-aligned 65,536-bit local
 * deduplication bitmap + 2,048-entry u32 ring buffer (8 KiB) and flushes in batches
 * via `VMCALL_SDK_SANCOV_FLUSH` (`0xca58`, mode `CALAMETRA_SANCOV_MODE_RING`).
 *
 * Zero per-edge VMCALL overhead: each newly-hit edge executes a few memory ops in
 * guest RAM, and flushes occur only when the 2,048-entry ring fills or when
 * `calametra_sancov_flush()` / `calametra_sancov_finish()` is called.
 *
 * Usage:
 *   Compile guest C/C++ workload with:
 *     clang -O2 -static -fsanitize-coverage=trace-pc-guard -I sdk/c workload.c -o init
 *   or with GCC (non-PIE deterministic addresses):
 *     gcc -O2 -static -no-pie -fsanitize-coverage=trace-pc -I sdk/c workload.c -o init
 *   Include this header in exactly ONE translation unit (e.g. main.c) after
 *   `#include "calametra_guest.h"`, and call `calametra_sancov_flush()` before
 *   `calametra_finish(code)` (or use `calametra_sancov_finish(code)`).
 */

#ifndef CALAMETRA_SANCOV_H
#define CALAMETRA_SANCOV_H

#include "calametra_guest.h"

#ifdef __cplusplus
extern "C" {
#endif

#if defined(__clang__) || defined(__GNUC__)
#define CALAMETRA_PAGE_ALIGNED __attribute__((aligned(4096)))
#define CALAMETRA_NOINLINE     __attribute__((noinline, unused))
#else
#define CALAMETRA_PAGE_ALIGNED
#define CALAMETRA_NOINLINE
#endif

#define CALAMETRA_SANCOV_RING_CAP 2048U
#define CALAMETRA_SANCOV_WORDS    1024U
#define CALAMETRA_SANCOV_ERR      (~0ULL)

static uint32_t calametra_sancov_ring[CALAMETRA_SANCOV_RING_CAP] CALAMETRA_PAGE_ALIGNED;
static uint64_t calametra_sancov_seen[CALAMETRA_SANCOV_WORDS] CALAMETRA_PAGE_ALIGNED;
/* `volatile` prevents optimizing compilers from assuming SanCov hooks cannot mutate the
 * ring length between calls in the same translation unit (`calametra_sancov_flush`). */
static volatile uint32_t calametra_sancov_ring_len = 0;
static volatile uint32_t calametra_sancov_next_id = 1;
static volatile int calametra_sancov_lock = 0;

CALAMETRA_NO_SANCOV
static inline void calametra_sancov_acquire(void) {
#if defined(__GNUC__) || defined(__clang__)
    while (__atomic_test_and_set(&calametra_sancov_lock, __ATOMIC_ACQUIRE)) {
#if defined(__x86_64__) || defined(__i386__)
        __asm__ volatile("pause" ::: "memory");
#endif
    }
#endif
}

CALAMETRA_NO_SANCOV
static inline void calametra_sancov_release(void) {
#if defined(__GNUC__) || defined(__clang__)
    __atomic_clear(&calametra_sancov_lock, __ATOMIC_RELEASE);
#endif
}

/* Flush helper called with `calametra_sancov_lock` already held. */
CALAMETRA_NO_SANCOV
static inline uint64_t calametra_sancov_flush_locked(void) {
    uint32_t count = calametra_sancov_ring_len;
    if (count == 0) {
        return 0;
    }
    if (count > CALAMETRA_SANCOV_RING_CAP) {
        count = CALAMETRA_SANCOV_RING_CAP;
    }
    __asm__ volatile("" ::: "memory");
    uint64_t ret = calametra_sancov_flush_ring(calametra_sancov_ring, (uint64_t)count);
    if (ret != CALAMETRA_SANCOV_ERR) {
        calametra_sancov_ring_len = 0;
    }
    return ret;
}

/* Flush all buffered new edge IDs in a single batched VMCALL (`0xca58`, ring mode).
 * `noinline` + `CALAMETRA_NO_SANCOV` prevents optimizing compilers from inlining the
 * spinlock critical section into an instrumented caller (which would deadlock on self-callback).
 * Thread-safe; retains buffered entries on error (`CALAMETRA_SANCOV_ERR`) for retry. */
CALAMETRA_NO_SANCOV CALAMETRA_NOINLINE
static uint64_t calametra_sancov_flush(void) {
    calametra_sancov_acquire();
    uint64_t ret = calametra_sancov_flush_locked();
    calametra_sancov_release();
    return ret;
}

/* Flush any buffered edges and signal Platform v3 clean finish (`0xca50`). */
CALAMETRA_NO_SANCOV CALAMETRA_NOINLINE
static void calametra_sancov_finish(uint64_t status) {
    (void)calametra_sancov_flush();
    calametra_finish(status);
}

/* Flush buffered edges before failing an `always` invariant so failing branches retain coverage. */
CALAMETRA_NO_SANCOV CALAMETRA_NOINLINE
static uint64_t calametra_sancov_assert_always(uint32_t id, uint64_t cond, uint64_t detail) {
    if (!cond) {
        (void)calametra_sancov_flush();
    }
    return calametra_assert_always(id, cond, detail);
}

/*
 * Compiler-invoked guard table initializer (`-fsanitize-coverage=trace-pc-guard`).
 * Assigns deterministic 1-based guard IDs modulo 65,535 (never 0, reserving 0 for
 * uninitialized guards).
 */
CALAMETRA_NO_SANCOV
void __sanitizer_cov_trace_pc_guard_init(uint32_t *start, uint32_t *stop) {
    if (start == stop || *start != 0) {
        return;
    }
    for (uint32_t *p = start; p < stop; ++p) {
        uint32_t id = calametra_sancov_next_id++;
        uint32_t slot = ((id - 1U) % 65535U) + 1U;
        *p = slot;
    }
}

/*
 * Compiler-invoked edge hook for Clang `-fsanitize-coverage=trace-pc-guard`.
 * Deduplicates against `calametra_sancov_seen` (8 KiB bitmap) and appends only
 * first-seen edges into `calametra_sancov_ring`, flushing in 2,048-edge batches.
 */
CALAMETRA_NO_SANCOV CALAMETRA_NOINLINE
static void calametra_sancov_record_edge(uint32_t edge_id) {
    uint32_t bit = edge_id & 0xFFFFU;
    uint32_t word = bit >> 6;
    uint64_t mask = 1ULL << (bit & 63U);
#if defined(__GNUC__) || defined(__clang__)
    /* Fast lock-free path for already-recorded edges. */
    if ((__atomic_load_n(&calametra_sancov_seen[word], __ATOMIC_RELAXED) & mask) != 0) {
        return;
    }
#else
    if ((calametra_sancov_seen[word] & mask) != 0) {
        return;
    }
#endif
    calametra_sancov_acquire();
    if ((calametra_sancov_seen[word] & mask) != 0) {
        calametra_sancov_release();
        return;
    }
    if (calametra_sancov_ring_len >= CALAMETRA_SANCOV_RING_CAP) {
        (void)calametra_sancov_flush_locked();
        if (calametra_sancov_ring_len >= CALAMETRA_SANCOV_RING_CAP) {
            /* Flush failed; leave `seen` bit clear so this edge can be retried later. */
            calametra_sancov_release();
            return;
        }
    }
#if defined(__GNUC__) || defined(__clang__)
    __atomic_store_n(&calametra_sancov_seen[word], calametra_sancov_seen[word] | mask,
                     __ATOMIC_RELAXED);
#else
    calametra_sancov_seen[word] |= mask;
#endif
    uint32_t idx = calametra_sancov_ring_len;
    calametra_sancov_ring[idx] = bit;
    calametra_sancov_ring_len = idx + 1U;
    if (calametra_sancov_ring_len >= CALAMETRA_SANCOV_RING_CAP) {
        (void)calametra_sancov_flush_locked();
    }
    calametra_sancov_release();
}

CALAMETRA_NO_SANCOV
void __sanitizer_cov_trace_pc_guard(uint32_t *guard) {
    if (!guard) {
        return;
    }
    uint32_t id = *guard;
    if (id == 0) {
        return;
    }
    calametra_sancov_record_edge(id);
}

/*
 * Compiler-invoked edge hook for GCC `-fsanitize-coverage=trace-pc` (for non-PIE
 * deterministic guest binaries where return addresses are fixed across replays).
 */
CALAMETRA_NO_SANCOV
void __sanitizer_cov_trace_pc(void) {
#if defined(__GNUC__) || defined(__clang__)
    uint64_t pc = (uint64_t)(uintptr_t)__builtin_return_address(0);
    uint64_t h = (pc ^ (pc >> 16)) * 0x9e3779b97f4a7c15ULL;
    uint32_t edge = (uint32_t)(((h >> 32) % 65535U) + 1U);
    calametra_sancov_record_edge(edge);
#endif
}

#ifdef __cplusplus
}
#endif

#endif /* CALAMETRA_SANCOV_H */
