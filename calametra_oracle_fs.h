/* SPDX-License-Identifier: MIT */
/*
 * Calametra reusable C storage / filesystem oracle templates (zero-heap, freestanding).
 *
 * Provides three composable oracles over `calametra_guest.h`:
 *   1. POSIX shadow model (`calametra_fs_shadow_t`): tracks live file size + FNV-1a-64
 *      content digest across write/unlink/rename/read.
 *   2. Traverse contract (`calametra_fs_traverse_t`): verifies block/inode traversal
 *      bounds, zero duplicate visits, and exact live-block count (no leaks).
 *   3. Crash-recovery durability (`calametra_fs_shadow_fsync_all` + `verify_post_crash`):
 *      checks fsynced files survive power loss intact and un-fsynced files never show
 *      torn third-state corruption.
 *
 * Works identically on bare-metal ARM-M/RV32/AArch64 MCUs (MMIO) and Linux x86-64 (VMCALL).
 */
#ifndef CALAMETRA_ORACLE_FS_H
#define CALAMETRA_ORACLE_FS_H

#include <stddef.h>
#include <stdint.h>
#include "calametra_guest.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef CALAMETRA_FS_SHADOW_MAX_FILES
#define CALAMETRA_FS_SHADOW_MAX_FILES 32u
#endif

#ifndef CALAMETRA_FS_TRAVERSE_MAX_BLOCKS
#define CALAMETRA_FS_TRAVERSE_MAX_BLOCKS 1024u
#endif

static inline uint64_t calametra_fs_fnv1a64(const void *data, size_t len)
{
    const uint8_t *p = (const uint8_t *)data;
    uint64_t h = UINT64_C(14695981039346656037);
    for (size_t i = 0; i < len; i++) {
        h ^= (uint64_t)p[i];
        h *= UINT64_C(1099511628211);
    }
    return h;
}

typedef struct {
    uint64_t path_hash;
    uint8_t used;
    uint8_t exists;
    uint8_t synced_exists;
    uint8_t dirty_since_sync;
    uint32_t size;
    uint32_t synced_size;
    uint64_t digest;
    uint64_t synced_digest;
} calametra_fs_shadow_entry_t;

typedef struct {
    calametra_fs_shadow_entry_t entries[CALAMETRA_FS_SHADOW_MAX_FILES];
    uint64_t evaluations;
} calametra_fs_shadow_t;

static inline void calametra_fs_shadow_init(calametra_fs_shadow_t *s)
{
    for (size_t i = 0; i < CALAMETRA_FS_SHADOW_MAX_FILES; i++) {
        s->entries[i].path_hash = 0;
        s->entries[i].used = 0;
        s->entries[i].exists = 0;
        s->entries[i].synced_exists = 0;
        s->entries[i].dirty_since_sync = 0;
        s->entries[i].size = 0;
        s->entries[i].synced_size = 0;
        s->entries[i].digest = 0;
        s->entries[i].synced_digest = 0;
    }
    s->evaluations = 0;
}

static inline calametra_fs_shadow_entry_t *calametra_fs_shadow_find_or_alloc(
    calametra_fs_shadow_t *s, uint64_t path_hash, int create)
{
    calametra_fs_shadow_entry_t *free_slot = NULL;
    for (size_t i = 0; i < CALAMETRA_FS_SHADOW_MAX_FILES; i++) {
        if (s->entries[i].used && s->entries[i].path_hash == path_hash) {
            return &s->entries[i];
        }
        if (!s->entries[i].used && free_slot == NULL) {
            free_slot = &s->entries[i];
        }
    }
    if (create && free_slot != NULL) {
        free_slot->used = 1;
        free_slot->path_hash = path_hash;
        free_slot->exists = 0;
        free_slot->synced_exists = 0;
        free_slot->dirty_since_sync = 0;
        free_slot->size = 0;
        free_slot->synced_size = 0;
        free_slot->digest = 0;
        free_slot->synced_digest = 0;
        return free_slot;
    }
    return NULL;
}

static inline int calametra_fs_shadow_write(
    calametra_fs_shadow_t *s, uint64_t path_hash, const void *buf, uint32_t len)
{
    calametra_fs_shadow_entry_t *e = calametra_fs_shadow_find_or_alloc(s, path_hash, 1);
    if (e == NULL) {
        return 0;
    }
    e->exists = 1;
    e->size = len;
    e->digest = calametra_fs_fnv1a64(buf, len);
    e->dirty_since_sync = 1;
    return 1;
}

static inline void calametra_fs_shadow_unlink(calametra_fs_shadow_t *s, uint64_t path_hash)
{
    calametra_fs_shadow_entry_t *e = calametra_fs_shadow_find_or_alloc(s, path_hash, 0);
    if (e != NULL) {
        e->exists = 0;
        e->size = 0;
        e->digest = 0;
        e->dirty_since_sync = 1;
    }
}

static inline int calametra_fs_shadow_rename(
    calametra_fs_shadow_t *s, uint64_t old_hash, uint64_t new_hash)
{
    if (old_hash == new_hash) {
        return 1;
    }
    calametra_fs_shadow_entry_t *src = calametra_fs_shadow_find_or_alloc(s, old_hash, 0);
    if (src == NULL || !src->exists) {
        return 0;
    }
    calametra_fs_shadow_entry_t *dst = calametra_fs_shadow_find_or_alloc(s, new_hash, 1);
    if (dst == NULL) {
        return 0;
    }
    dst->exists = 1;
    dst->size = src->size;
    dst->digest = src->digest;
    dst->dirty_since_sync = 1;
    src->exists = 0;
    src->size = 0;
    src->digest = 0;
    src->dirty_since_sync = 1;
    return 1;
}

static inline void calametra_fs_shadow_fsync_all(calametra_fs_shadow_t *s)
{
    uint64_t live = 0;
    for (size_t i = 0; i < CALAMETRA_FS_SHADOW_MAX_FILES; i++) {
        if (!s->entries[i].used) {
            continue;
        }
        s->entries[i].synced_exists = s->entries[i].exists;
        s->entries[i].synced_size = s->entries[i].size;
        s->entries[i].synced_digest = s->entries[i].digest;
        s->entries[i].dirty_since_sync = 0;
        if (s->entries[i].synced_exists) {
            live++;
        }
    }
    CALAMETRA_ASSERT_REACHABLE("fs.crash.fsync_all", live);
}

static inline int calametra_fs_shadow_verify_read(
    calametra_fs_shadow_t *s, uint64_t path_hash, int actual_exists,
    const void *actual_buf, uint32_t actual_len)
{
    s->evaluations++;
    calametra_fs_shadow_entry_t *e = calametra_fs_shadow_find_or_alloc(s, path_hash, 0);
    int expected_exists = (e != NULL && e->exists) ? 1 : 0;
    int exists_ok = ((actual_exists ? 1 : 0) == expected_exists);
    CALAMETRA_ASSERT_ALWAYS("fs.shadow.exists_match", exists_ok, s->evaluations);
    if (!exists_ok || !expected_exists) {
        CALAMETRA_METRIC("fs.shadow.evaluations", s->evaluations);
        return exists_ok;
    }
    int size_ok = (actual_len == e->size);
    CALAMETRA_ASSERT_ALWAYS("fs.shadow.size_match", size_ok, actual_len);
    uint64_t actual_digest = calametra_fs_fnv1a64(actual_buf, actual_len);
    int digest_ok = (actual_digest == e->digest);
    CALAMETRA_ASSERT_ALWAYS("fs.shadow.content_match", digest_ok, actual_digest);
    CALAMETRA_METRIC("fs.shadow.evaluations", s->evaluations);
    return size_ok && digest_ok;
}

static inline int calametra_fs_shadow_verify_post_crash(
    calametra_fs_shadow_t *s, uint64_t path_hash, int actual_exists,
    const void *actual_buf, uint32_t actual_len)
{
    s->evaluations++;
    calametra_fs_shadow_entry_t *e = calametra_fs_shadow_find_or_alloc(s, path_hash, 0);
    if (e == NULL) {
        int ok = (actual_exists == 0);
        CALAMETRA_ASSERT_ALWAYS("fs.crash.no_phantom_file", ok, s->evaluations);
        return ok;
    }
    uint64_t actual_digest = actual_exists ? calametra_fs_fnv1a64(actual_buf, actual_len) : 0;
    int ex = actual_exists ? 1 : 0;
    int matches_synced = (ex == (int)e->synced_exists) &&
        (!ex || (actual_len == e->synced_size && actual_digest == e->synced_digest));
    int matches_latest = (ex == (int)e->exists) &&
        (!ex || (actual_len == e->size && actual_digest == e->digest));
    if (!e->dirty_since_sync) {
        CALAMETRA_ASSERT_ALWAYS("fs.crash.fsynced_durable", matches_synced, actual_len);
        CALAMETRA_METRIC("fs.crash.evaluations", s->evaluations);
        return matches_synced;
    }
    int ok = matches_synced || matches_latest;
    CALAMETRA_ASSERT_ALWAYS("fs.crash.no_torn_content", ok, actual_digest);
    CALAMETRA_METRIC("fs.crash.evaluations", s->evaluations);
    return ok;
}

typedef struct {
    uint32_t total_blocks;
    uint32_t visited_count;
    uint64_t bitmap[(CALAMETRA_FS_TRAVERSE_MAX_BLOCKS + 63u) / 64u];
} calametra_fs_traverse_t;

static inline void calametra_fs_traverse_init(calametra_fs_traverse_t *t, uint32_t total_blocks)
{
    t->total_blocks = total_blocks;
    t->visited_count = 0;
    size_t words = (CALAMETRA_FS_TRAVERSE_MAX_BLOCKS + 63u) / 64u;
    for (size_t i = 0; i < words; i++) {
        t->bitmap[i] = 0;
    }
}

static inline int calametra_fs_traverse_visit(calametra_fs_traverse_t *t, uint32_t block_id)
{
    int in_bounds = (block_id < t->total_blocks) && (block_id < CALAMETRA_FS_TRAVERSE_MAX_BLOCKS);
    CALAMETRA_ASSERT_ALWAYS("fs.traverse.block_in_bounds", in_bounds, block_id);
    if (!in_bounds) {
        return 0;
    }
    uint32_t word = block_id >> 6;
    uint64_t mask = UINT64_C(1) << (block_id & 63u);
    int dup = (t->bitmap[word] & mask) != 0;
    CALAMETRA_ASSERT_ALWAYS("fs.traverse.no_duplicate_visit", !dup, block_id);
    if (!dup) {
        t->bitmap[word] |= mask;
        t->visited_count++;
    }
    return !dup;
}

static inline int calametra_fs_traverse_finish(calametra_fs_traverse_t *t, uint32_t expected_live)
{
    int ok = (t->visited_count == expected_live);
    CALAMETRA_ASSERT_ALWAYS("fs.traverse.live_count_match", ok, t->visited_count);
    CALAMETRA_METRIC("fs.traverse.visited_blocks", t->visited_count);
    return ok;
}

#ifdef __cplusplus
}
#endif

#endif /* CALAMETRA_ORACLE_FS_H */
