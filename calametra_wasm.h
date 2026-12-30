/* SPDX-License-Identifier: MIT */
/*
 * Calametra WASM Peripheral Model Guest SDK for C/C++.
 *
 * Zero-dependency deterministic `"calametra"` host import bindings for
 * `calametra build-wasm <model.c|model.cpp>` (or `clang`/`clang++ --target=wasm32
 * -nostdlib -Wl,--no-entry -Wl,--export-dynamic -Wl,--allow-undefined`, plus
 * `-fno-exceptions -fno-rtti` for C++).
 *
 * Define `CALAMETRA_SDK_LOCAL_STUB` before including this header to compile
 * and unit-test models natively on a developer host outside wasm32.
 */

#ifndef CALAMETRA_WASM_H
#define CALAMETRA_WASM_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CALAMETRA_WASM_SDK_VERSION_MAJOR 0
#define CALAMETRA_WASM_SDK_VERSION_MINOR 4
#define CALAMETRA_WASM_SDK_VERSION_PATCH 0
#define CALAMETRA_WASM_SDK_VERSION "0.4.0"

#define CALAMETRA_WASM_STEP_CONTINUE  0
#define CALAMETRA_WASM_STEP_MILESTONE 1

#define CALAMETRA_SENSOR_MODE_NOISE    0
#define CALAMETRA_SENSOR_MODE_DRIFT    1
#define CALAMETRA_SENSOR_MODE_BIAS     2
#define CALAMETRA_SENSOR_MODE_STUCK_AT 3
#define CALAMETRA_SENSOR_MODE_DROPOUT  4

#if defined(__wasm32__)

#define CALAMETRA_WASM_IMPORT(name) \
    __attribute__((import_module("calametra"), import_name(name)))
#define CALAMETRA_WASM_EXPORT(name) \
    __attribute__((export_name(name)))

CALAMETRA_WASM_IMPORT("time_ns")
int64_t calametra_wasm_time_ns(void);

CALAMETRA_WASM_IMPORT("choose")
int64_t calametra_wasm_choose(int32_t site, int64_t options);

CALAMETRA_WASM_IMPORT("bus_send")
int32_t calametra_wasm_bus_send(int32_t bus_id, int64_t header, const void *ptr, int32_t len);

CALAMETRA_WASM_IMPORT("bus_send_to")
int32_t calametra_wasm_bus_send_to(int32_t bus_id, int32_t peer, int64_t header,
                                   const void *ptr, int32_t len);

CALAMETRA_WASM_IMPORT("bus_recv")
int32_t calametra_wasm_bus_recv(int32_t bus_id, void *ptr, int32_t max_len);

CALAMETRA_WASM_IMPORT("trace")
void calametra_wasm_trace(int32_t kind, int64_t a, int64_t b);

CALAMETRA_WASM_IMPORT("irq_raise")
void calametra_wasm_irq_raise(int32_t line);

CALAMETRA_WASM_IMPORT("setup_complete")
void calametra_wasm_setup_complete(int64_t flags);

CALAMETRA_WASM_IMPORT("assert_always")
int32_t calametra_wasm_assert_always(int32_t id, int32_t cond, int64_t detail);

CALAMETRA_WASM_IMPORT("assert_sometimes")
void calametra_wasm_assert_sometimes(int32_t id, int32_t cond, int64_t detail);

CALAMETRA_WASM_IMPORT("assert_reachable")
void calametra_wasm_assert_reachable(int32_t id, int64_t detail);

CALAMETRA_WASM_IMPORT("rand_u64")
int64_t calametra_wasm_rand_u64(void);

CALAMETRA_WASM_IMPORT("metric")
void calametra_wasm_metric(int32_t id, int64_t value);

CALAMETRA_WASM_IMPORT("sensor_perturb")
int64_t calametra_wasm_sensor_perturb(int32_t channel, int64_t raw_value, int32_t mode, int64_t param);

/*
 * Signal completion. On wasm32, clean milestones (status == 0) are returned
 * from `step()` via `CALAMETRA_WASM_STEP_MILESTONE` (1); a non-zero failure
 * status traps immediately via `__builtin_trap()` (fail-closed, matching
 * `sdk/rust` and `sdk/wasm/calametra-wasm`).
 */
static inline void calametra_wasm_finish(uint64_t status) {
    if (status != 0) {
        __builtin_trap();
    }
}

#elif defined(CALAMETRA_SDK_LOCAL_STUB)

#define CALAMETRA_WASM_IMPORT(name)
#define CALAMETRA_WASM_EXPORT(name)

static uint64_t calametra_wasm_local_rng_state = 0x9e3779b97f4a7c15ULL;
static uint64_t calametra_wasm_local_finish_calls = 0;
static uint64_t calametra_wasm_local_last_finish = 0;

static inline void calametra_wasm_local_seed(uint64_t seed) {
    calametra_wasm_local_rng_state = seed ? seed : 0x9e3779b97f4a7c15ULL;
}

static inline int64_t calametra_wasm_time_ns(void) { return 0; }

static inline int64_t calametra_wasm_choose(int32_t site, int64_t options) {
    (void)site;
    (void)options;
    return 0;
}

static inline int32_t calametra_wasm_bus_send(int32_t bus_id, int64_t header,
                                              const void *ptr, int32_t len) {
    (void)bus_id;
    (void)header;
    (void)ptr;
    (void)len;
    return 0;
}

static inline int32_t calametra_wasm_bus_send_to(int32_t bus_id, int32_t peer, int64_t header,
                                                 const void *ptr, int32_t len) {
    (void)bus_id;
    (void)peer;
    (void)header;
    (void)ptr;
    (void)len;
    return 0;
}

static inline int32_t calametra_wasm_bus_recv(int32_t bus_id, void *ptr, int32_t max_len) {
    (void)bus_id;
    (void)ptr;
    (void)max_len;
    return -1;
}

static inline void calametra_wasm_trace(int32_t kind, int64_t a, int64_t b) {
    (void)kind;
    (void)a;
    (void)b;
}

static inline void calametra_wasm_irq_raise(int32_t line) { (void)line; }

static inline void calametra_wasm_setup_complete(int64_t flags) { (void)flags; }

static inline int32_t calametra_wasm_assert_always(int32_t id, int32_t cond, int64_t detail) {
    (void)id;
    (void)detail;
    return cond ? 0 : 1;
}

static inline void calametra_wasm_assert_sometimes(int32_t id, int32_t cond, int64_t detail) {
    (void)id;
    (void)cond;
    (void)detail;
}

static inline void calametra_wasm_assert_reachable(int32_t id, int64_t detail) {
    (void)id;
    (void)detail;
}

static inline int64_t calametra_wasm_rand_u64(void) {
    uint64_t z = (calametra_wasm_local_rng_state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return (int64_t)(z ^ (z >> 31));
}

static inline void calametra_wasm_metric(int32_t id, int64_t value) {
    (void)id;
    (void)value;
}

static inline int64_t calametra_wasm_sensor_perturb(int32_t channel, int64_t raw_value,
                                                    int32_t mode, int64_t param) {
    (void)channel;
    (void)mode;
    (void)param;
    return raw_value;
}

static inline void calametra_wasm_finish(uint64_t status) {
    calametra_wasm_local_finish_calls += 1;
    calametra_wasm_local_last_finish = status;
}

#else
#error "calametra_wasm.h requires a wasm32 target or -DCALAMETRA_SDK_LOCAL_STUB"
#endif

/* Unified convenience wrappers matching `calametra_guest.h` and `sdk/wasm/calametra-wasm`. */
static inline uint64_t calametra_time_ns(void) {
    return (uint64_t)calametra_wasm_time_ns();
}

static inline uint64_t calametra_choose(uint32_t site, uint64_t options) {
    return (uint64_t)calametra_wasm_choose((int32_t)site, (int64_t)options);
}

static inline int64_t calametra_sensor_perturb(uint32_t channel, int64_t raw_value,
                                               int32_t mode, int64_t param) {
    return calametra_wasm_sensor_perturb((int32_t)channel, raw_value, mode, param);
}

static inline int32_t calametra_bus_send(int32_t bus_id, uint64_t header,
                                         const void *ptr, int32_t len) {
    return calametra_wasm_bus_send(bus_id, (int64_t)header, ptr, len);
}

static inline int32_t calametra_bus_send_to(int32_t bus_id, int32_t peer, uint64_t header,
                                            const void *ptr, int32_t len) {
    return calametra_wasm_bus_send_to(bus_id, peer, (int64_t)header, ptr, len);
}

static inline int32_t calametra_bus_recv(int32_t bus_id, void *ptr, int32_t max_len) {
    return calametra_wasm_bus_recv(bus_id, ptr, max_len);
}

static inline void calametra_trace(uint16_t kind, uint64_t a, uint64_t b) {
    calametra_wasm_trace((int32_t)kind, (int64_t)a, (int64_t)b);
}

static inline void calametra_irq_raise(int32_t line) {
    calametra_wasm_irq_raise(line);
}

static inline void calametra_setup_complete(uint64_t flags) {
    calametra_wasm_setup_complete((int64_t)flags);
}

static inline int32_t calametra_assert_always(uint32_t id, uint64_t cond, uint64_t detail) {
    return calametra_wasm_assert_always((int32_t)id, cond ? 1 : 0, (int64_t)detail);
}

static inline int32_t calametra_assert_always_or_unreachable(uint32_t id, uint64_t cond, uint64_t detail) {
    return calametra_wasm_assert_always((int32_t)id, cond ? 1 : 0, (int64_t)detail);
}

static inline int32_t calametra_assert_unreachable(uint32_t id, uint64_t detail) {
    return calametra_wasm_assert_always((int32_t)id, 0, (int64_t)detail);
}

static inline void calametra_assert_sometimes(uint32_t id, uint64_t cond, uint64_t detail) {
    calametra_wasm_assert_sometimes((int32_t)id, cond ? 1 : 0, (int64_t)detail);
}

static inline void calametra_assert_reachable(uint32_t id, uint64_t detail) {
    calametra_wasm_assert_reachable((int32_t)id, (int64_t)detail);
}

static inline uint64_t calametra_rand_u64(void) {
    return (uint64_t)calametra_wasm_rand_u64();
}

static inline void calametra_metric(uint32_t id, uint64_t value) {
    calametra_wasm_metric((int32_t)id, (int64_t)value);
}

static inline void calametra_finish(uint64_t status) {
    calametra_wasm_finish(status);
}

/*
 * String-named assertions & WASM custom section (`calametra.catalog`) emission.
 *
 * Declare catalog entries at file scope with `CALAMETRA_WASM_DEFINE_*` (emits exact `CCAT` v1
 * records into custom section 0 `calametra.catalog` with 0 bytes in WASM Data section 11 on
 * `__wasm32__`, and compiles cleanly as a static string on native `CALAMETRA_SDK_LOCAL_STUB`
 * builds). Pass the declared symbol to `calametra_wasm_*_named(...)` at call sites.
 */
#define CALAMETRA_CATALOG_KIND_ALWAYS                1U
#define CALAMETRA_CATALOG_KIND_SOMETIMES             2U
#define CALAMETRA_CATALOG_KIND_REACHABLE             3U
#define CALAMETRA_CATALOG_KIND_METRIC                4U
#define CALAMETRA_CATALOG_KIND_ALWAYS_OR_UNREACHABLE 5U
#define CALAMETRA_CATALOG_KIND_UNREACHABLE           6U

static inline uint32_t calametra_catalog_id(uint8_t kind, const char *name) {
    uint32_t hash = 0U;
    switch (kind) {
        case CALAMETRA_CATALOG_KIND_ALWAYS:                hash = 0x5916da7aU; break; /* fnv1a_32("always:")                */
        case CALAMETRA_CATALOG_KIND_SOMETIMES:             hash = 0x26a44c81U; break; /* fnv1a_32("sometimes:")             */
        case CALAMETRA_CATALOG_KIND_REACHABLE:             hash = 0x12daa6beU; break; /* fnv1a_32("reachable:")             */
        case CALAMETRA_CATALOG_KIND_METRIC:                hash = 0xb9e6d5e1U; break; /* fnv1a_32("metric:")                */
        case CALAMETRA_CATALOG_KIND_ALWAYS_OR_UNREACHABLE: hash = 0xd3687ec1U; break; /* fnv1a_32("always_or_unreachable:") */
        case CALAMETRA_CATALOG_KIND_UNREACHABLE:           hash = 0xcbef3291U; break; /* fnv1a_32("unreachable:")           */
        default: return 0U;
    }
    if (name) {
#if defined(__clang__)
#pragma clang loop unroll(full)
#endif
        for (uint32_t i = 0U; i < 128U; ++i) {
            unsigned char c = (unsigned char)name[i];
            if (c == 0U) {
                break;
            }
            hash ^= (uint32_t)c;
            hash *= 0x01000193U;
        }
    }
    return hash;
}

#define CALAMETRA_WASM_STR_INNER(x) #x
#define CALAMETRA_WASM_STR(x) CALAMETRA_WASM_STR_INNER(x)

#if defined(__GNUC__) || defined(__clang__)
#define CALAMETRA_WASM_UNUSED __attribute__((unused))
#else
#define CALAMETRA_WASM_UNUSED
#endif

#if defined(__wasm32__)
#define CALAMETRA_WASM_DEFINE_CATALOG(SYM, kind_str, name_lit) \
    __asm__( \
        ".section .custom_section.calametra.catalog,\"\",@\n" \
        ".ascii \"CCAT\"\n" \
        ".byte 1, " kind_str "\n" \
        ".int16 1\n" \
        ".int32 0\n" \
        ".int32 " CALAMETRA_WASM_STR(__LINE__) "\n" \
        ".int16 2f - 1f\n" \
        ".int16 3f - 2f\n" \
        "1: .ascii \"" "" name_lit "" "\"\n" \
        "2: .ascii \"" __FILE__ "\"\n" \
        "3: .text\n" \
    ); \
    typedef char SYM##_calametra_len_check[(sizeof("" name_lit "") >= 2U && sizeof("" name_lit "") <= 129U) ? 1 : -1] CALAMETRA_WASM_UNUSED; \
    static const char SYM[] CALAMETRA_WASM_UNUSED = "" name_lit ""
#else
#define CALAMETRA_WASM_DEFINE_CATALOG(SYM, kind_str, name_lit) \
    typedef char SYM##_calametra_len_check[(sizeof("" name_lit "") >= 2U && sizeof("" name_lit "") <= 129U) ? 1 : -1] CALAMETRA_WASM_UNUSED; \
    static const char SYM[] CALAMETRA_WASM_UNUSED = "" name_lit ""
#endif

#define CALAMETRA_WASM_DEFINE_ALWAYS(SYM, name_lit) \
    CALAMETRA_WASM_DEFINE_CATALOG(SYM, "1", name_lit)

#define CALAMETRA_WASM_DEFINE_ALWAYS_OR_UNREACHABLE(SYM, name_lit) \
    CALAMETRA_WASM_DEFINE_CATALOG(SYM, "5", name_lit)

#define CALAMETRA_WASM_DEFINE_UNREACHABLE(SYM, name_lit) \
    CALAMETRA_WASM_DEFINE_CATALOG(SYM, "6", name_lit)

#define CALAMETRA_WASM_DEFINE_SOMETIMES(SYM, name_lit) \
    CALAMETRA_WASM_DEFINE_CATALOG(SYM, "2", name_lit)

#define CALAMETRA_WASM_DEFINE_REACHABLE(SYM, name_lit) \
    CALAMETRA_WASM_DEFINE_CATALOG(SYM, "3", name_lit)

#define CALAMETRA_WASM_DEFINE_METRIC(SYM, name_lit) \
    CALAMETRA_WASM_DEFINE_CATALOG(SYM, "4", name_lit)

#define CALAMETRA_WASM_FNV1A_PREFIX_ALWAYS                0x5916da7aU /* fnv1a_32("always:")                */
#define CALAMETRA_WASM_FNV1A_PREFIX_SOMETIMES             0x26a44c81U /* fnv1a_32("sometimes:")             */
#define CALAMETRA_WASM_FNV1A_PREFIX_REACHABLE             0x12daa6beU /* fnv1a_32("reachable:")             */
#define CALAMETRA_WASM_FNV1A_PREFIX_METRIC                0xb9e6d5e1U /* fnv1a_32("metric:")                */
#define CALAMETRA_WASM_FNV1A_PREFIX_ALWAYS_OR_UNREACHABLE 0xd3687ec1U /* fnv1a_32("always_or_unreachable:") */
#define CALAMETRA_WASM_FNV1A_PREFIX_UNREACHABLE           0xcbef3291U /* fnv1a_32("unreachable:")           */

#define CALAMETRA_WASM_FNV_B1(h, s, n, i) \
    (((uint32_t)(h) ^ (((uint32_t)(i) < (uint32_t)(n)) ? (uint32_t)(unsigned char)(s)[((uint32_t)(i) < (uint32_t)(n)) ? (uint32_t)(i) : 0U] : 0U)) \
     * (((uint32_t)(i) < (uint32_t)(n)) ? 0x01000193U : 1U))
#define CALAMETRA_WASM_FNV_B4(h, s, n, i) \
    CALAMETRA_WASM_FNV_B1(CALAMETRA_WASM_FNV_B1(CALAMETRA_WASM_FNV_B1(CALAMETRA_WASM_FNV_B1((h), (s), (n), (i)), (s), (n), (i) + 1U), (s), (n), (i) + 2U), (s), (n), (i) + 3U)
#define CALAMETRA_WASM_FNV_B16(h, s, n, i) \
    CALAMETRA_WASM_FNV_B4(CALAMETRA_WASM_FNV_B4(CALAMETRA_WASM_FNV_B4(CALAMETRA_WASM_FNV_B4((h), (s), (n), (i)), (s), (n), (i) + 4U), (s), (n), (i) + 8U), (s), (n), (i) + 12U)
#define CALAMETRA_WASM_FNV_B64(h, s, n, i) \
    CALAMETRA_WASM_FNV_B16(CALAMETRA_WASM_FNV_B16(CALAMETRA_WASM_FNV_B16(CALAMETRA_WASM_FNV_B16((h), (s), (n), (i)), (s), (n), (i) + 16U), (s), (n), (i) + 32U), (s), (n), (i) + 48U)
#define CALAMETRA_WASM_CATALOG_ID_LIT(prefix_hash, name_arr) \
    CALAMETRA_WASM_FNV_B64(CALAMETRA_WASM_FNV_B64((prefix_hash), (name_arr), (sizeof(name_arr) - 1U), 0U), (name_arr), (sizeof(name_arr) - 1U), 64U)

#define calametra_wasm_assert_always_named(name_arr, cond, detail) \
    calametra_wasm_assert_always( \
        (int32_t)CALAMETRA_WASM_CATALOG_ID_LIT(CALAMETRA_WASM_FNV1A_PREFIX_ALWAYS, (name_arr)), \
        (cond) ? 1 : 0, \
        (int64_t)(detail))

#define calametra_wasm_assert_always_or_unreachable_named(name_arr, cond, detail) \
    calametra_wasm_assert_always( \
        (int32_t)CALAMETRA_WASM_CATALOG_ID_LIT(CALAMETRA_WASM_FNV1A_PREFIX_ALWAYS_OR_UNREACHABLE, (name_arr)), \
        (cond) ? 1 : 0, \
        (int64_t)(detail))

#define calametra_wasm_assert_unreachable_named(name_arr, detail) \
    calametra_wasm_assert_always( \
        (int32_t)CALAMETRA_WASM_CATALOG_ID_LIT(CALAMETRA_WASM_FNV1A_PREFIX_UNREACHABLE, (name_arr)), \
        0, \
        (int64_t)(detail))

#define calametra_wasm_assert_sometimes_named(name_arr, cond, detail) \
    calametra_wasm_assert_sometimes( \
        (int32_t)CALAMETRA_WASM_CATALOG_ID_LIT(CALAMETRA_WASM_FNV1A_PREFIX_SOMETIMES, (name_arr)), \
        (cond) ? 1 : 0, \
        (int64_t)(detail))

#define calametra_wasm_assert_reachable_named(name_arr, detail) \
    calametra_wasm_assert_reachable( \
        (int32_t)CALAMETRA_WASM_CATALOG_ID_LIT(CALAMETRA_WASM_FNV1A_PREFIX_REACHABLE, (name_arr)), \
        (int64_t)(detail))

#define calametra_wasm_metric_named(name_arr, value) \
    calametra_wasm_metric( \
        (int32_t)CALAMETRA_WASM_CATALOG_ID_LIT(CALAMETRA_WASM_FNV1A_PREFIX_METRIC, (name_arr)), \
        (int64_t)(value))

#ifdef __cplusplus
}
#endif

#endif /* CALAMETRA_WASM_H */
