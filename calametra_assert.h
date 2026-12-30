/* SPDX-License-Identifier: MIT */
/*
 * Calametra firmware SDK assertion markers, wire version 1.
 *
 * Header-only, over calametra_record (calametra_fw.h / calametra_fw.c).
 * Each marker is a declared name given a stable id by the universe's
 * properties (`<id>: always|sometimes|reachable|unreachable <name>`):
 *
 *   calametra_always(len <= ROW, "telemetry.row.fits", sample_no, len);
 *   calametra_sometimes(retries > 0, "telemetry.retried", sample_no, retries);
 *   calametra_reachable("telemetry.fallback", sample_no, 0);
 *   calametra_unreachable("telemetry.corrupt", sample_no, crc);
 *
 * A false `always` and a reached `unreachable` fail the run (the reserved
 * `fw.assert_failed` signal). A false `sometimes` and an unreached
 * `reachable` do not: across a campaign (a search's runs) each must be true
 * or reached in at least one run (crates/core/src/assertion.rs).
 *
 * With CALAMETRA_SDK_DISABLE every call compiles to nothing.
 */
#ifndef CALAMETRA_ASSERT_H
#define CALAMETRA_ASSERT_H

#include "calametra_fw.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Record kinds written to COMMIT, after calametra_fw.h's 1-3. */
#define CALAMETRA_KIND_SOMETIMES_HELD 4u
#define CALAMETRA_KIND_SOMETIMES_MISSED 5u
#define CALAMETRA_KIND_REACHED 6u
#define CALAMETRA_KIND_UNREACHABLE 7u

#ifndef CALAMETRA_SDK_DISABLE

/* An `always` assertion (calametra_assert under its marker name). */
static inline void calametra_always(int condition, const char *name, uint64_t key, uint32_t details)
{
    calametra_record(condition ? CALAMETRA_KIND_ASSERT_HELD : CALAMETRA_KIND_ASSERT_FAILED, name, key, details);
}

/* A `sometimes` assertion: true in at least one run of a campaign. */
static inline void calametra_sometimes(int condition, const char *name, uint64_t key, uint32_t details)
{
    calametra_record(condition ? CALAMETRA_KIND_SOMETIMES_HELD : CALAMETRA_KIND_SOMETIMES_MISSED, name, key, details);
}

/* A `reachable` marker: reached in at least one run of a campaign. */
static inline void calametra_reachable(const char *name, uint64_t key, uint32_t details)
{
    calametra_record(CALAMETRA_KIND_REACHED, name, key, details);
}

/* An `unreachable` marker: reaching it fails the run. */
static inline void calametra_unreachable(const char *name, uint64_t key, uint32_t details)
{
    calametra_record(CALAMETRA_KIND_UNREACHABLE, name, key, details);
}

#else

#define calametra_always(condition, name, key, details) ((void)0)
#define calametra_sometimes(condition, name, key, details) ((void)0)
#define calametra_reachable(name, key, details) ((void)0)
#define calametra_unreachable(name, key, details) ((void)0)

#endif

#ifdef __cplusplus
}
#endif

#endif /* CALAMETRA_ASSERT_H */
