/* SPDX-License-Identifier: MIT */
/*
 * Calametra firmware SDK, wire version 1. See calametra_fw.h.
 */
#include "calametra_fw.h"

#ifndef CALAMETRA_SDK_DISABLE

static inline void calametra_write(uint32_t offset, uint32_t value)
{
    *(volatile uint32_t *)(uintptr_t)(CALAMETRA_SDK_WINDOW + offset) = value;
}

int calametra_present(void)
{
    return *(volatile uint32_t *)(uintptr_t)(CALAMETRA_SDK_WINDOW + CALAMETRA_REG_ID) == CALAMETRA_SDK_ID;
}

void calametra_record(uint32_t kind, const char *name, uint64_t key, uint32_t details)
{
    /* The name, four bytes per store, little-endian, NUL-padded in its
     * last word (no word at all after a name whose length is a multiple
     * of four: the commit ends it). */
    const unsigned char *p = (const unsigned char *)name;
    for (;;) {
        uint32_t word = 0;
        unsigned i;
        int ended = 0;
        for (i = 0; i < 4u; i++) {
            if (p[i] == 0) {
                ended = 1;
                break;
            }
            word |= (uint32_t)p[i] << (8u * i);
        }
        if (ended && i == 0u) {
            break;
        }
        calametra_write(CALAMETRA_REG_NAME, word);
        if (ended) {
            break;
        }
        p += 4;
    }
    calametra_write(CALAMETRA_REG_KEY_LO, (uint32_t)key);
    calametra_write(CALAMETRA_REG_KEY_HI, (uint32_t)(key >> 32));
    calametra_write(CALAMETRA_REG_DETAILS, details);
    calametra_write(CALAMETRA_REG_COMMIT, kind);
}

void calametra_event(const char *name, uint64_t key, uint32_t details)
{
    calametra_record(CALAMETRA_KIND_EVENT, name, key, details);
}

void calametra_assert(int condition, const char *name, uint64_t key, uint32_t details)
{
    calametra_record(condition ? CALAMETRA_KIND_ASSERT_HELD : CALAMETRA_KIND_ASSERT_FAILED, name, key, details);
}

#endif
