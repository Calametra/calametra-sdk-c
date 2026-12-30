/*
 * Calametra System Runtime Guest SDK
 *
 * Portable C99/C11 single-header x86-64 guest interface for deterministic
 * simulation workloads running inside Calametra Platform v3 Linux VMs.
 *
 * VMCALL ABI (rbx = leaf, return value in rax):
 *   0xca50  calametra_finish(code: rax)
 *   0xca52  calametra_setup_complete(flags: rcx) -> rax=0
 *   0xca53  calametra_assert_always(id: rcx, cond: rdx, detail: rsi) -> rax=(0 ok, 1 fail)
 *   0xca54  calametra_assert_sometimes(id: rcx, cond: rdx, detail: rsi) -> rax=0
 *   0xca55  calametra_assert_reachable(id: rcx, detail: rdx) -> rax=0
 *   0xca56  calametra_rand_u64() -> rax=deterministic u64 from Universe ChoiceLog
 *   0xca57  calametra_metric(id: rcx, value: rdx) -> rax=0
 *   0xca58  calametra_sancov_flush_*(gva: rcx, len: rdx, mode: rsi) -> rax=newly_set_bits
 *   0xca59  calametra_fault_hook_*(kind: rcx, tag: rdx) -> rax=(0 normal, 1 fail / preset)
 *
 * Define CALAMETRA_SDK_LOCAL_STUB before including this header to compile
 * and test the exact same instrumented workload on a local developer host
 * outside Calametra VMX.
 */

#ifndef CALAMETRA_GUEST_H
#define CALAMETRA_GUEST_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef CALAMETRA_SDK_VERSION
#define CALAMETRA_SDK_VERSION_MAJOR 0
#define CALAMETRA_SDK_VERSION_MINOR 3
#define CALAMETRA_SDK_VERSION_PATCH 2
#define CALAMETRA_SDK_VERSION "0.3.2"
#endif

#define CALAMETRA_VMCALL_FINISH           0xca50UL
#define CALAMETRA_VMCALL_SETUP_COMPLETE   0xca52UL
#define CALAMETRA_VMCALL_ASSERT_ALWAYS    0xca53UL
#define CALAMETRA_VMCALL_ASSERT_SOMETIMES 0xca54UL
#define CALAMETRA_VMCALL_ASSERT_REACHABLE 0xca55UL
#define CALAMETRA_VMCALL_RAND_U64         0xca56UL
#define CALAMETRA_VMCALL_METRIC           0xca57UL
#define CALAMETRA_VMCALL_SANCOV_FLUSH     0xca58UL
#define CALAMETRA_VMCALL_FAULT_HOOK       0xca59UL

#define CALAMETRA_SANCOV_MODE_BITMAP      0UL
#define CALAMETRA_SANCOV_MODE_RING        1UL
#define CALAMETRA_SANCOV_MAX_FLUSH_BYTES  8192UL

#define CALAMETRA_FAULT_HOOK_ALLOC        1UL
#define CALAMETRA_FAULT_HOOK_FD           2UL
#define CALAMETRA_FAULT_HOOK_SLAB_QUERY   3UL

#ifndef CALAMETRA_NO_SANCOV
#if defined(__clang__)
#define CALAMETRA_NO_SANCOV __attribute__((no_sanitize("coverage")))
#elif defined(__GNUC__)
#define CALAMETRA_NO_SANCOV __attribute__((no_sanitize_coverage))
#else
#define CALAMETRA_NO_SANCOV
#endif
#endif

#ifdef CALAMETRA_SDK_LOCAL_STUB

#include <stdio.h>
#include <stdlib.h>

static uint64_t calametra_local_rng_state = 0x9e3779b97f4a7c15ULL;

static inline void calametra_local_seed(uint64_t seed) {
    calametra_local_rng_state = seed ? seed : 0x9e3779b97f4a7c15ULL;
}

static inline int calametra_sdk_present(void) {
    return 1;
}

static inline uint64_t calametra_setup_complete(uint64_t flags) {
    fprintf(stderr, "[calametra-sdk:local] setup_complete flags=%llu\n",
            (unsigned long long)flags);
    return 0;
}

static inline uint64_t calametra_assert_always(uint32_t id, uint64_t cond, uint64_t detail) {
    if (!cond) {
        fprintf(stderr, "[calametra-sdk:local] FAIL always id=%u detail=%llu\n",
                id, (unsigned long long)detail);
        return 1;
    }
    return 0;
}

static inline uint64_t calametra_assert_sometimes(uint32_t id, uint64_t cond, uint64_t detail) {
    fprintf(stderr, "[calametra-sdk:local] sometimes id=%u cond=%llu detail=%llu\n",
            id, (unsigned long long)(cond != 0), (unsigned long long)detail);
    return 0;
}

static inline uint64_t calametra_assert_reachable(uint32_t id, uint64_t detail) {
    fprintf(stderr, "[calametra-sdk:local] reachable id=%u detail=%llu\n",
            id, (unsigned long long)detail);
    return 0;
}

static inline uint64_t calametra_rand_u64(void) {
    uint64_t z = (calametra_local_rng_state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

static inline uint64_t calametra_metric(uint32_t id, uint64_t value) {
    fprintf(stderr, "[calametra-sdk:local] metric id=%u value=%llu\n",
            id, (unsigned long long)value);
    return 0;
}

CALAMETRA_NO_SANCOV
static inline uint64_t calametra_sancov_flush_bitmap(const uint64_t *bitmap, uint64_t byte_len) {
    (void)bitmap;
    (void)byte_len;
    return 0;
}

CALAMETRA_NO_SANCOV
static inline uint64_t calametra_sancov_flush_ring(const uint32_t *ring, uint64_t count) {
    (void)ring;
    (void)count;
    return 0;
}

static inline uint64_t calametra_fault_hook_alloc(uint64_t tag) {
    (void)tag;
    return 0;
}

static inline uint64_t calametra_fault_hook_fd(uint64_t tag) {
    (void)tag;
    return 0;
}

static inline uint64_t calametra_fault_hook_slab_preset(void) {
    return 0;
}

static inline void calametra_finish(uint64_t status) {
    fprintf(stderr, "[calametra-sdk:local] finish status=%llu\n",
            (unsigned long long)status);
    exit(status == 0 ? 0 : 1);
}

#elif defined(__x86_64__)

static inline int calametra_sdk_present(void) {
    return 1;
}

CALAMETRA_NO_SANCOV
static inline uint64_t calametra_vmcall3(uint64_t leaf, uint64_t arg1,
                                         uint64_t arg2, uint64_t arg3) {
    uint64_t ret = 0;
    __asm__ volatile(
        "vmcall"
        : "=a"(ret)
        : "b"(leaf), "c"(arg1), "d"(arg2), "S"(arg3)
        : "memory"
    );
    return ret;
}

static inline uint64_t calametra_setup_complete(uint64_t flags) {
    return calametra_vmcall3(CALAMETRA_VMCALL_SETUP_COMPLETE, flags, 0, 0);
}

static inline uint64_t calametra_assert_always(uint32_t id, uint64_t cond, uint64_t detail) {
    return calametra_vmcall3(CALAMETRA_VMCALL_ASSERT_ALWAYS, (uint64_t)id, cond ? 1ULL : 0ULL, detail);
}

static inline uint64_t calametra_assert_sometimes(uint32_t id, uint64_t cond, uint64_t detail) {
    return calametra_vmcall3(CALAMETRA_VMCALL_ASSERT_SOMETIMES, (uint64_t)id, cond ? 1ULL : 0ULL, detail);
}

static inline uint64_t calametra_assert_reachable(uint32_t id, uint64_t detail) {
    return calametra_vmcall3(CALAMETRA_VMCALL_ASSERT_REACHABLE, (uint64_t)id, detail, 0);
}

static inline uint64_t calametra_rand_u64(void) {
    return calametra_vmcall3(CALAMETRA_VMCALL_RAND_U64, 0, 0, 0);
}

static inline uint64_t calametra_metric(uint32_t id, uint64_t value) {
    return calametra_vmcall3(CALAMETRA_VMCALL_METRIC, (uint64_t)id, value, 0);
}

CALAMETRA_NO_SANCOV
static inline uint64_t calametra_sancov_flush_bitmap(const uint64_t *bitmap, uint64_t byte_len) {
    return calametra_vmcall3(CALAMETRA_VMCALL_SANCOV_FLUSH, (uint64_t)(uintptr_t)bitmap, byte_len,
                             CALAMETRA_SANCOV_MODE_BITMAP);
}

CALAMETRA_NO_SANCOV
static inline uint64_t calametra_sancov_flush_ring(const uint32_t *ring, uint64_t count) {
    return calametra_vmcall3(CALAMETRA_VMCALL_SANCOV_FLUSH, (uint64_t)(uintptr_t)ring,
                             count * sizeof(uint32_t), CALAMETRA_SANCOV_MODE_RING);
}

static inline uint64_t calametra_fault_hook_alloc(uint64_t tag) {
    return calametra_vmcall3(CALAMETRA_VMCALL_FAULT_HOOK, CALAMETRA_FAULT_HOOK_ALLOC, tag, 0);
}

static inline uint64_t calametra_fault_hook_fd(uint64_t tag) {
    return calametra_vmcall3(CALAMETRA_VMCALL_FAULT_HOOK, CALAMETRA_FAULT_HOOK_FD, tag, 0);
}

static inline uint64_t calametra_fault_hook_slab_preset(void) {
    return calametra_vmcall3(CALAMETRA_VMCALL_FAULT_HOOK, CALAMETRA_FAULT_HOOK_SLAB_QUERY, 0, 0);
}

#if defined(__linux__) && !defined(__KERNEL__)
/*
 * Apply the branch-selected deterministic kernel failslab / fail_page_alloc
 * preset (from `calametra_fault_hook_slab_preset()`) to Linux debugfs knobs.
 * Requires `guest/linux/fault_injection.config.fragment` (`CONFIG_DEBUG_FS`,
 * `CONFIG_FAULT_INJECTION`, `CONFIG_FAILSLAB`, `CONFIG_FAIL_PAGE_ALLOC`) and
 * debugfs mounted at `/sys/kernel/debug`.
 *
 * Returns the applied preset code (0 if no slab fault is armed on this branch).
 */
static inline int calametra_write_debugfs_knob(const char *path, const char *val) {
    extern int open(const char *, int, ...);
    extern long write(int, const void *, unsigned long);
    extern int close(int);
    int fd = open(path, 1 /* O_WRONLY */);
    if (fd < 0) return -1;
    unsigned long n = 0;
    while (val[n] != '\0') n++;
    long wr = write(fd, val, n);
    close(fd);
    return wr == (long)n ? 0 : -1;
}

static inline int calametra_write_debugfs_knob_at(
    const char *root,
    const char *subpath,
    const char *val
) {
    char path[160];
    unsigned long i = 0;
    while (root[i] != '\0' && i < sizeof(path) - 2) { path[i] = root[i]; i++; }
    unsigned long j = 0;
    while (subpath[j] != '\0' && i < sizeof(path) - 1) { path[i++] = subpath[j++]; }
    if (subpath[j] != '\0') return -1;
    path[i] = '\0';
    return calametra_write_debugfs_knob(path, val);
}

/*
 * Returns:
 *   0  — no slab preset armed on this branch
 *  >0  — applied preset code (all required debugfs writes succeeded)
 *  -1  — failed to write one or more debugfs knobs (fail-closed)
 */
static inline int32_t calametra_apply_kernel_fault_preset_raw(
    const char *debugfs_root,
    uint64_t raw
) {
    uint32_t preset = (uint32_t)(raw & 0xffUL);
    uint32_t prob = (uint32_t)((raw >> 8) & 0xffUL);
    if (preset == 0U || prob == 0U) return 0;
    char pbuf[8];
    unsigned int p = prob > 100U ? 100U : prob;
    int pos = 0;
    if (p >= 100U) { pbuf[pos++] = '1'; pbuf[pos++] = '0'; pbuf[pos++] = '0'; }
    else if (p >= 10U) { pbuf[pos++] = (char)('0' + (p / 10U)); pbuf[pos++] = (char)('0' + (p % 10U)); }
    else { pbuf[pos++] = (char)('0' + p); }
    pbuf[pos] = '\0';
    if (calametra_write_debugfs_knob_at(debugfs_root, "/failslab/probability", pbuf) != 0) return -1;
    if (calametra_write_debugfs_knob_at(debugfs_root, "/failslab/interval", "1") != 0) return -1;
    if (calametra_write_debugfs_knob_at(debugfs_root, "/failslab/times", "-1") != 0) return -1;
    if (calametra_write_debugfs_knob_at(debugfs_root, "/failslab/space", "0") != 0) return -1;
    if (calametra_write_debugfs_knob_at(debugfs_root, "/failslab/verbose", "0") != 0) return -1;
    if (preset >= 2U) {
        if (calametra_write_debugfs_knob_at(debugfs_root, "/fail_page_alloc/probability", pbuf) != 0) return -1;
        if (calametra_write_debugfs_knob_at(debugfs_root, "/fail_page_alloc/interval", "1") != 0) return -1;
        if (calametra_write_debugfs_knob_at(debugfs_root, "/fail_page_alloc/times", "-1") != 0) return -1;
        if (calametra_write_debugfs_knob_at(debugfs_root, "/fail_page_alloc/space", "0") != 0) return -1;
        if (calametra_write_debugfs_knob_at(debugfs_root, "/fail_page_alloc/verbose", "0") != 0) return -1;
    }
    return (int32_t)preset;
}

static inline int32_t calametra_apply_kernel_fault_preset_at(const char *debugfs_root) {
    return calametra_apply_kernel_fault_preset_raw(debugfs_root, calametra_fault_hook_slab_preset());
}

static inline int32_t calametra_apply_kernel_fault_preset(void) {
    return calametra_apply_kernel_fault_preset_at("/sys/kernel/debug");
}
#endif
static inline void calametra_finish(uint64_t status) {
    __asm__ volatile(
        "vmcall"
        :
        : "b"(CALAMETRA_VMCALL_FINISH), "a"(status)
        : "memory"
    );
}

#elif defined(__arm__) || defined(__thumb__) || defined(__riscv) || defined(__aarch64__)

/*
 * Generic MCU MMIO SDK Window (0x5FFFF000..0x5FFFF100).
 * Automatically exposed by DeviceFactory on ARM-M, RISC-V RV32, and AArch64 MCUs.
 *
 * Multi-register MMIO calls are wrapped in a minimal interrupt-save/restore critical
 * section so ISRs cannot interleave ARG0..ARG3 / CMD / RESULT_LO..HI (M4). Define
 * CALAMETRA_SDK_NO_IRQ_MASK when calling from unprivileged Thread mode without MSR/CSR
 * access.
 */
#define CALAMETRA_MMIO_SDK_BASE      0x5FFFF000UL
#define CALAMETRA_MMIO_SDK_ID        0xCA1A0001UL
#define CALAMETRA_MMIO_SDK_CAP_V3    0x00000002UL
#define CALAMETRA_MMIO_REG_ID        0x00UL
#define CALAMETRA_MMIO_REG_CAP       0x18UL
#define CALAMETRA_MMIO_REG_ARG0      0x20UL
#define CALAMETRA_MMIO_REG_ARG1      0x24UL
#define CALAMETRA_MMIO_REG_ARG2      0x28UL
#define CALAMETRA_MMIO_REG_ARG3      0x2CUL
#define CALAMETRA_MMIO_REG_CMD       0x30UL
#define CALAMETRA_MMIO_REG_RESULT_LO 0x34UL
#define CALAMETRA_MMIO_REG_RESULT_HI 0x38UL
#define CALAMETRA_MMIO_REG_STATUS    0x3CUL

static inline uintptr_t calametra_irq_save(void) {
#if defined(CALAMETRA_SDK_NO_IRQ_MASK)
    __asm__ volatile("" ::: "memory");
    return 0;
#elif (defined(__arm__) || defined(__thumb__)) && \
      defined(__ARM_ARCH_PROFILE) && (__ARM_ARCH_PROFILE == 'M')
    uint32_t primask = 0;
    __asm__ volatile("mrs %0, primask\ncpsid i" : "=r"(primask) :: "memory");
    return (uintptr_t)primask;
#elif defined(__riscv)
    uintptr_t mstatus = 0;
    __asm__ volatile("csrrci %0, mstatus, 8" : "=r"(mstatus) :: "memory");
    return mstatus;
#elif defined(__aarch64__)
    /* Platform v3 AArch64 DeviceFactory has no architectural IRQ controller yet; DAIF MSRs are unmodeled. */
    __asm__ volatile("" ::: "memory");
    return 0;
#else
    __asm__ volatile("" ::: "memory");
    return 0;
#endif
}

static inline void calametra_irq_restore(uintptr_t saved) {
#if defined(CALAMETRA_SDK_NO_IRQ_MASK)
    (void)saved;
    __asm__ volatile("" ::: "memory");
#elif (defined(__arm__) || defined(__thumb__)) && \
      defined(__ARM_ARCH_PROFILE) && (__ARM_ARCH_PROFILE == 'M')
    __asm__ volatile("msr primask, %0" :: "r"((uint32_t)saved) : "memory");
#elif defined(__riscv)
    if ((saved & 8U) != 0U) {
        __asm__ volatile("csrsi mstatus, 8" ::: "memory");
    } else {
        __asm__ volatile("" ::: "memory");
    }
#elif defined(__aarch64__)
    (void)saved;
    __asm__ volatile("" ::: "memory");
#else
    (void)saved;
    __asm__ volatile("" ::: "memory");
#endif
}

static inline void calametra_mmio_write32(uint32_t off, uint32_t val) {
    *(volatile uint32_t *)(uintptr_t)(CALAMETRA_MMIO_SDK_BASE + off) = val;
}

static inline uint32_t calametra_mmio_read32(uint32_t off) {
    return *(volatile uint32_t *)(uintptr_t)(CALAMETRA_MMIO_SDK_BASE + off);
}

static inline int calametra_sdk_present(void) {
    return calametra_mmio_read32(CALAMETRA_MMIO_REG_ID) == CALAMETRA_MMIO_SDK_ID &&
           (calametra_mmio_read32(CALAMETRA_MMIO_REG_CAP) & CALAMETRA_MMIO_SDK_CAP_V3) != 0U;
}

static inline uint64_t calametra_setup_complete(uint64_t flags) {
    uintptr_t irq = calametra_irq_save();
    calametra_mmio_write32(CALAMETRA_MMIO_REG_ARG0, (uint32_t)(flags & 0xFFFFFFFFULL));
    calametra_mmio_write32(CALAMETRA_MMIO_REG_ARG1, (uint32_t)(flags >> 32));
    calametra_mmio_write32(CALAMETRA_MMIO_REG_CMD, (uint32_t)CALAMETRA_VMCALL_SETUP_COMPLETE);
    uint64_t rc = (uint64_t)calametra_mmio_read32(CALAMETRA_MMIO_REG_STATUS);
    calametra_irq_restore(irq);
    return rc;
}

static inline uint64_t calametra_assert_always(uint32_t id, uint64_t cond, uint64_t detail) {
    uintptr_t irq = calametra_irq_save();
    calametra_mmio_write32(CALAMETRA_MMIO_REG_ARG0, id);
    calametra_mmio_write32(CALAMETRA_MMIO_REG_ARG1, cond ? 1U : 0U);
    calametra_mmio_write32(CALAMETRA_MMIO_REG_ARG2, (uint32_t)(detail & 0xFFFFFFFFULL));
    calametra_mmio_write32(CALAMETRA_MMIO_REG_ARG3, (uint32_t)(detail >> 32));
    calametra_mmio_write32(CALAMETRA_MMIO_REG_CMD, (uint32_t)CALAMETRA_VMCALL_ASSERT_ALWAYS);
    uint64_t rc = (uint64_t)calametra_mmio_read32(CALAMETRA_MMIO_REG_STATUS);
    calametra_irq_restore(irq);
    return rc;
}

static inline uint64_t calametra_assert_sometimes(uint32_t id, uint64_t cond, uint64_t detail) {
    uintptr_t irq = calametra_irq_save();
    calametra_mmio_write32(CALAMETRA_MMIO_REG_ARG0, id);
    calametra_mmio_write32(CALAMETRA_MMIO_REG_ARG1, cond ? 1U : 0U);
    calametra_mmio_write32(CALAMETRA_MMIO_REG_ARG2, (uint32_t)(detail & 0xFFFFFFFFULL));
    calametra_mmio_write32(CALAMETRA_MMIO_REG_ARG3, (uint32_t)(detail >> 32));
    calametra_mmio_write32(CALAMETRA_MMIO_REG_CMD, (uint32_t)CALAMETRA_VMCALL_ASSERT_SOMETIMES);
    uint64_t rc = (uint64_t)calametra_mmio_read32(CALAMETRA_MMIO_REG_STATUS);
    calametra_irq_restore(irq);
    return rc;
}

static inline uint64_t calametra_assert_reachable(uint32_t id, uint64_t detail) {
    uintptr_t irq = calametra_irq_save();
    calametra_mmio_write32(CALAMETRA_MMIO_REG_ARG0, id);
    calametra_mmio_write32(CALAMETRA_MMIO_REG_ARG1, (uint32_t)(detail & 0xFFFFFFFFULL));
    calametra_mmio_write32(CALAMETRA_MMIO_REG_ARG2, (uint32_t)(detail >> 32));
    calametra_mmio_write32(CALAMETRA_MMIO_REG_CMD, (uint32_t)CALAMETRA_VMCALL_ASSERT_REACHABLE);
    uint64_t rc = (uint64_t)calametra_mmio_read32(CALAMETRA_MMIO_REG_STATUS);
    calametra_irq_restore(irq);
    return rc;
}

static inline uint64_t calametra_rand_u64(void) {
    uintptr_t irq = calametra_irq_save();
    calametra_mmio_write32(CALAMETRA_MMIO_REG_CMD, (uint32_t)CALAMETRA_VMCALL_RAND_U64);
    uint64_t lo = (uint64_t)calametra_mmio_read32(CALAMETRA_MMIO_REG_RESULT_LO);
    uint64_t hi = (uint64_t)calametra_mmio_read32(CALAMETRA_MMIO_REG_RESULT_HI);
    calametra_irq_restore(irq);
    return lo | (hi << 32);
}

static inline uint64_t calametra_metric(uint32_t id, uint64_t value) {
    uintptr_t irq = calametra_irq_save();
    calametra_mmio_write32(CALAMETRA_MMIO_REG_ARG0, id);
    calametra_mmio_write32(CALAMETRA_MMIO_REG_ARG1, (uint32_t)(value & 0xFFFFFFFFULL));
    calametra_mmio_write32(CALAMETRA_MMIO_REG_ARG2, (uint32_t)(value >> 32));
    calametra_mmio_write32(CALAMETRA_MMIO_REG_CMD, (uint32_t)CALAMETRA_VMCALL_METRIC);
    uint64_t rc = (uint64_t)calametra_mmio_read32(CALAMETRA_MMIO_REG_STATUS);
    calametra_irq_restore(irq);
    return rc;
}

static inline void calametra_finish(uint64_t status) {
    uintptr_t irq = calametra_irq_save();
    calametra_mmio_write32(CALAMETRA_MMIO_REG_ARG0, (uint32_t)(status & 0xFFFFFFFFULL));
    calametra_mmio_write32(CALAMETRA_MMIO_REG_ARG1, (uint32_t)(status >> 32));
    calametra_mmio_write32(CALAMETRA_MMIO_REG_CMD, (uint32_t)CALAMETRA_VMCALL_FINISH);
    calametra_irq_restore(irq);
}

#else
#error "calametra_guest.h requires x86_64, ARM/Thumb, RISC-V, AArch64, or -DCALAMETRA_SDK_LOCAL_STUB"
#endif

/*
 * String-named assertions & compile-time non-loaded `.calametra.catalog` v1 emission.
 *
 * All four named macros return `uint64_t` (matching the raw `u32` functions), evaluate `cond`
 * and `detail`/`value` exactly once, and emit `SHF_ALLOC = 0` ELF `.calametra.catalog` records
 * with `FLAG_PACKER_HASH = 0x0001` (0 bytes in `PT_LOAD` / MCU flash / guest RAM).
 */
#define CALAMETRA_CATALOG_KIND_ALWAYS    1U
#define CALAMETRA_CATALOG_KIND_SOMETIMES 2U
#define CALAMETRA_CATALOG_KIND_REACHABLE 3U
#define CALAMETRA_CATALOG_KIND_METRIC    4U

/*
 * Precomputed FNV-1a-32 states after hashing the domain-separation prefix (`"{kind_tag}:"`),
 * plus an unrolled 128-byte compile-time folding helper so GCC and Clang both fold string
 * literals to a single immediate `u32` at `-O2` with 0 bytes in `.rodata` / `PT_LOAD`.
 */
#define CALAMETRA_FNV1A_PREFIX_ALWAYS    0x5916da7aU /* fnv1a_32("always:")    */
#define CALAMETRA_FNV1A_PREFIX_SOMETIMES 0x26a44c81U /* fnv1a_32("sometimes:") */
#define CALAMETRA_FNV1A_PREFIX_REACHABLE 0x12daa6beU /* fnv1a_32("reachable:") */
#define CALAMETRA_FNV1A_PREFIX_METRIC    0xb9e6d5e1U /* fnv1a_32("metric:")    */

static inline uint32_t calametra_catalog_id(uint8_t kind, const char *name) {
    const char *prefix = "";
    switch (kind) {
        case CALAMETRA_CATALOG_KIND_ALWAYS:    prefix = "always:";    break;
        case CALAMETRA_CATALOG_KIND_SOMETIMES: prefix = "sometimes:"; break;
        case CALAMETRA_CATALOG_KIND_REACHABLE: prefix = "reachable:"; break;
        case CALAMETRA_CATALOG_KIND_METRIC:    prefix = "metric:";    break;
        default: return 0U;
    }
    uint32_t hash = 0x811c9dc5UL;
    while (*prefix) {
        hash ^= (uint32_t)(unsigned char)(*prefix++);
        hash *= 0x01000193UL;
    }
    if (name) {
        while (*name) {
            hash ^= (uint32_t)(unsigned char)(*name++);
            hash *= 0x01000193UL;
        }
    }
    return hash;
}

#define CALAMETRA_FNV_B1(h, s, n, i) \
    (((uint32_t)(h) ^ (((uint32_t)(i) < (uint32_t)(n)) ? (uint32_t)(unsigned char)(s)[((uint32_t)(i) < (uint32_t)(n)) ? (uint32_t)(i) : 0U] : 0U)) \
     * (((uint32_t)(i) < (uint32_t)(n)) ? 0x01000193U : 1U))
#define CALAMETRA_FNV_B4(h, s, n, i) \
    CALAMETRA_FNV_B1(CALAMETRA_FNV_B1(CALAMETRA_FNV_B1(CALAMETRA_FNV_B1((h), (s), (n), (i)), (s), (n), (i) + 1U), (s), (n), (i) + 2U), (s), (n), (i) + 3U)
#define CALAMETRA_FNV_B16(h, s, n, i) \
    CALAMETRA_FNV_B4(CALAMETRA_FNV_B4(CALAMETRA_FNV_B4(CALAMETRA_FNV_B4((h), (s), (n), (i)), (s), (n), (i) + 4U), (s), (n), (i) + 8U), (s), (n), (i) + 12U)
#define CALAMETRA_FNV_B64(h, s, n, i) \
    CALAMETRA_FNV_B16(CALAMETRA_FNV_B16(CALAMETRA_FNV_B16(CALAMETRA_FNV_B16((h), (s), (n), (i)), (s), (n), (i) + 16U), (s), (n), (i) + 32U), (s), (n), (i) + 48U)
#define CALAMETRA_CATALOG_ID_LIT(prefix_hash, name_lit) \
    CALAMETRA_FNV_B64(CALAMETRA_FNV_B64((prefix_hash), ("" name_lit ""), (sizeof("" name_lit "") - 1U), 0U), ("" name_lit ""), (sizeof("" name_lit "") - 1U), 64U)

#define CALAMETRA_STR_INNER(x) #x
#define CALAMETRA_STR(x) CALAMETRA_STR_INNER(x)

#if defined(__ELF__)
#define CALAMETRA_EMIT_ELF_CATALOG(kind_str, name_lit) \
    do { \
        (void)sizeof(char[(sizeof("" name_lit "") >= 2U && sizeof("" name_lit "") <= 129U) ? 1 : -1]); \
        __asm__ volatile( \
            ".pushsection .calametra.catalog,\"\",%progbits\n" \
            ".ascii \"CCAT\"\n" \
            ".byte 1, " kind_str "\n" \
            ".2byte 1\n" \
            ".4byte 0\n" \
            ".4byte " CALAMETRA_STR(__LINE__) "\n" \
            ".2byte 2f - 1f\n" \
            ".2byte 3f - 2f\n" \
            "1: .ascii \"" "" name_lit "" "\"\n" \
            "2: .ascii \"" __FILE__ "\"\n" \
            "3: .popsection\n" \
        ); \
    } while (0)
#else
#define CALAMETRA_EMIT_ELF_CATALOG(kind_str, name_lit) \
    do { \
        (void)sizeof(char[(sizeof("" name_lit "") >= 2U && sizeof("" name_lit "") <= 129U) ? 1 : -1]); \
    } while (0)
#endif

#define CALAMETRA_ASSERT_ALWAYS(name_lit, cond, detail) \
    __extension__ ({ \
        CALAMETRA_EMIT_ELF_CATALOG("1", name_lit); \
        calametra_assert_always( \
            CALAMETRA_CATALOG_ID_LIT(CALAMETRA_FNV1A_PREFIX_ALWAYS, name_lit), \
            (cond), (detail)); \
    })

#define CALAMETRA_ASSERT_SOMETIMES(name_lit, cond, detail) \
    __extension__ ({ \
        CALAMETRA_EMIT_ELF_CATALOG("2", name_lit); \
        calametra_assert_sometimes( \
            CALAMETRA_CATALOG_ID_LIT(CALAMETRA_FNV1A_PREFIX_SOMETIMES, name_lit), \
            (cond), (detail)); \
    })

#define CALAMETRA_ASSERT_REACHABLE(name_lit, detail) \
    __extension__ ({ \
        CALAMETRA_EMIT_ELF_CATALOG("3", name_lit); \
        calametra_assert_reachable( \
            CALAMETRA_CATALOG_ID_LIT(CALAMETRA_FNV1A_PREFIX_REACHABLE, name_lit), \
            (detail)); \
    })

#define CALAMETRA_METRIC(name_lit, value) \
    __extension__ ({ \
        CALAMETRA_EMIT_ELF_CATALOG("4", name_lit); \
        calametra_metric( \
            CALAMETRA_CATALOG_ID_LIT(CALAMETRA_FNV1A_PREFIX_METRIC, name_lit), \
            (value)); \
    })

#ifdef __cplusplus
}
#endif

#endif /* CALAMETRA_GUEST_H */
