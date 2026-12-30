/* SPDX-License-Identifier: MIT */
/*
 * Calametra firmware SDK, wire version 1.
 *
 * Reports events and assertions from firmware running in a Calametra
 * universe to the universe's one oracle stream, through a reserved MMIO
 * window the device model decodes (crates/core/src/sdk.rs). No libc, no
 * heap, no interrupts: plain volatile 32-bit stores, so it builds for
 * ESP-IDF, Zephyr and bare metal alike (C99, freestanding).
 *
 *   calametra_event("telemetry.sample", sample_no, temperature);
 *   calametra_assert(written == len, "db.write.complete", sample_no, written);
 *
 * Event shape: (name, key, details). `name` must be declared for this
 * domain in the universe spec's `$.events`; `key` is what keyed
 * properties (each / unique / require) correlate; `details` is a 32-bit
 * word carried beside the observation. A held assertion is an observation
 * of its name; a failed one is the reserved `fw.assert_failed` signal (a
 * finding) whose detail names the assertion.
 *
 * The window exists only inside a Calametra universe that declares SDK
 * names for the domain. On real silicon the address is unmapped: build
 * with CALAMETRA_SDK_DISABLE (every call compiles to nothing) for images
 * that leave the universe. An undeclared name, a name longer than 64 bytes
 * or any other misuse stops the run fail-closed rather than being dropped.
 *
 * Supported models: ESP32-C3 and STM32F1/F4 (window at 0x5FFFF000).
 */
#ifndef CALAMETRA_FW_H
#define CALAMETRA_FW_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef CALAMETRA_SDK_VERSION
#define CALAMETRA_SDK_VERSION_MAJOR 0
#define CALAMETRA_SDK_VERSION_MINOR 4
#define CALAMETRA_SDK_VERSION_PATCH 0
#define CALAMETRA_SDK_VERSION "0.4.0"
#endif

#ifndef CALAMETRA_SDK_WINDOW
#define CALAMETRA_SDK_WINDOW 0x5FFFF000u
#endif

#define CALAMETRA_SDK_ID 0xCA1A0001u

/* Window registers (byte offsets). */
#define CALAMETRA_REG_ID 0x00u
#define CALAMETRA_REG_NAME 0x04u
#define CALAMETRA_REG_KEY_LO 0x08u
#define CALAMETRA_REG_KEY_HI 0x0Cu
#define CALAMETRA_REG_DETAILS 0x10u
#define CALAMETRA_REG_COMMIT 0x14u

/* Record kinds written to COMMIT. */
#define CALAMETRA_KIND_EVENT 1u
#define CALAMETRA_KIND_ASSERT_HELD 2u
#define CALAMETRA_KIND_ASSERT_FAILED 3u

#ifndef CALAMETRA_SDK_DISABLE

/* 1 when the window answers (inside a universe that reserved it). Reading
 * it outside one is a bus fault on silicon, and a fail-closed stop in a
 * universe that did not reserve it. */
int calametra_present(void);

/* Report event `name` with `key` and `details`. */
void calametra_event(const char *name, uint64_t key, uint32_t details);

/* Report assertion `name`: held when `condition` is non-zero. */
void calametra_assert(int condition, const char *name, uint64_t key, uint32_t details);

/* Write one record of `kind` (one of CALAMETRA_KIND_*). */
void calametra_record(uint32_t kind, const char *name, uint64_t key, uint32_t details);

#else

#define calametra_present() 0
#define calametra_event(name, key, details) ((void)0)
#define calametra_assert(condition, name, key, details) ((void)0)
#define calametra_record(kind, name, key, details) ((void)0)

#endif

#ifdef __cplusplus
}
#endif

#endif /* CALAMETRA_FW_H */
