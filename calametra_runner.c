/*
 * calametra-runner — Minimal deterministic guest workload driver runner.
 *
 * Discovers executable workload scripts/binaries inside a drivers directory
 * (default: /opt/calametra/drivers) using deterministic lexicographical ordering:
 *   first_*    — executed once before calametra_setup_complete(0)
 *   driver_*   — selected deterministically via calametra_rand_u64() across --rounds
 *   anytime_*  — interleaved between driver rounds via calametra_rand_u64()
 *   finally_*  — executed once after all rounds before calametra_finish(status)
 *
 * Built-in SDK IDs emitted by calametra-runner (reserved 9000..9099):
 *   reachable 9001: runner_started (detail = total discovered drivers)
 *   reachable 9002: setup_phase_done (detail = first_* count)
 *   reachable 9003: rounds_completed (detail = rounds executed)
 *   always    9010: first_* / finally_* driver exited cleanly (detail = exit status)
 *   always    9011: at least one driver executed across runner lifecycle (fail-closed zero-exec)
 *   metric    9020: driver_invocations
 *   metric    9021: driver_failures
 */

#define _POSIX_C_SOURCE 200809L

#include <dirent.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "calametra_guest.h"

#define MAX_DRIVERS 64
#define MAX_PATH_LEN 512

typedef struct {
    char paths[MAX_DRIVERS][MAX_PATH_LEN];
    size_t count;
} DriverList;

static int cmp_str(const void *a, const void *b) {
    return strcmp((const char *)a, (const char *)b);
}

static int parse_u64_strict(const char *s, uint64_t *out) {
    if (!s || s[0] < '0' || s[0] > '9') {
        return -1;
    }
    char *end = NULL;
    errno = 0;
    unsigned long long v = strtoull(s, &end, 0);
    if (errno != 0 || end == s || *end != '\0') {
        return -1;
    }
    *out = (uint64_t)v;
    return 0;
}

static int list_add(DriverList *list, const char *dir, const char *name) {
    if (list->count >= MAX_DRIVERS) {
        fprintf(stderr, "calametra-runner: driver category exceeded MAX_DRIVERS (%d)\n", MAX_DRIVERS);
        return -1;
    }
    int n = snprintf(list->paths[list->count], MAX_PATH_LEN, "%s/%s", dir, name);
    if (n <= 0 || (size_t)n >= MAX_PATH_LEN) {
        fprintf(stderr, "calametra-runner: driver path too long: %s/%s\n", dir, name);
        return -1;
    }
    list->count++;
    return 0;
}

static void list_sort(DriverList *list) {
    if (list->count > 1) {
        qsort(list->paths, list->count, MAX_PATH_LEN, cmp_str);
    }
}

static int run_driver(const char *path) {
    pid_t pid = fork();
    if (pid < 0) {
        return -1;
    }
    if (pid == 0) {
        execl(path, path, (char *)NULL);
        _exit(127);
    }
    int status = 0;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) {
            return -1;
        }
    }
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    return 128 + WTERMSIG(status);
}

int main(int argc, char **argv) {
    const char *dir = "/opt/calametra/drivers";
    uint64_t rounds = 4;
    int skip_finish = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--dir") == 0 && i + 1 < argc) {
            dir = argv[++i];
        } else if (strcmp(argv[i], "--rounds") == 0 && i + 1 < argc) {
            if (parse_u64_strict(argv[++i], &rounds) != 0 || rounds == 0) {
                fprintf(stderr, "calametra-runner: invalid --rounds value (must be >= 1): %s\n", argv[i]);
                return 2;
            }
        } else if (strcmp(argv[i], "--no-finish") == 0) {
            skip_finish = 1;
        } else {
            fprintf(stderr, "calametra-runner: unknown or incomplete option: %s\n", argv[i]);
            return 2;
        }
    }

    DIR *dp = opendir(dir);
    if (!dp) {
        fprintf(stderr, "calametra-runner: cannot open %s: %s\n", dir, strerror(errno));
        return 2;
    }

    DriverList first = { .count = 0 };
    DriverList drivers = { .count = 0 };
    DriverList anytime = { .count = 0 };
    DriverList finally_list = { .count = 0 };

    struct dirent *ent;
    for (;;) {
        errno = 0;
        ent = readdir(dp);
        if (ent == NULL) {
            if (errno != 0) {
                fprintf(stderr, "calametra-runner: readdir failed on %s: %s\n", dir, strerror(errno));
                closedir(dp);
                return 2;
            }
            break;
        }
        if (ent->d_name[0] == '.') {
            continue;
        }
        int is_known_prefix = strncmp(ent->d_name, "first_", 6) == 0 ||
                              strncmp(ent->d_name, "driver_", 7) == 0 ||
                              strncmp(ent->d_name, "anytime_", 8) == 0 ||
                              strncmp(ent->d_name, "finally_", 8) == 0;
        if (!is_known_prefix) {
            continue;
        }
        char full[MAX_PATH_LEN];
        int n = snprintf(full, sizeof(full), "%s/%s", dir, ent->d_name);
        if (n <= 0 || (size_t)n >= sizeof(full)) {
            fprintf(stderr, "calametra-runner: driver path exceeds %d bytes: %s/%s\n",
                    MAX_PATH_LEN, dir, ent->d_name);
            closedir(dp);
            return 2;
        }
        struct stat st;
        if (stat(full, &st) != 0) {
            fprintf(stderr, "calametra-runner: stat failed for %s: %s\n", full, strerror(errno));
            closedir(dp);
            return 2;
        }
        if (!S_ISREG(st.st_mode) || (st.st_mode & 0111) == 0) {
            continue;
        }
        int add_rc = 0;
        if (strncmp(ent->d_name, "first_", 6) == 0) {
            add_rc = list_add(&first, dir, ent->d_name);
        } else if (strncmp(ent->d_name, "driver_", 7) == 0) {
            add_rc = list_add(&drivers, dir, ent->d_name);
        } else if (strncmp(ent->d_name, "anytime_", 8) == 0) {
            add_rc = list_add(&anytime, dir, ent->d_name);
        } else {
            add_rc = list_add(&finally_list, dir, ent->d_name);
        }
        if (add_rc != 0) {
            closedir(dp);
            return 2;
        }
    }
    closedir(dp);

    list_sort(&first);
    list_sort(&drivers);
    list_sort(&anytime);
    list_sort(&finally_list);

    uint64_t total_found = (uint64_t)(first.count + drivers.count + anytime.count + finally_list.count);
    if (total_found == 0) {
        fprintf(stderr, "calametra-runner: no executable drivers found in %s\n", dir);
        return 2;
    }
    calametra_assert_reachable(9001, total_found);

    uint64_t invocations = 0;
    uint64_t failures = 0;

    for (size_t i = 0; i < first.count; i++) {
        invocations++;
        int rc = run_driver(first.paths[i]);
        if (rc != 0) {
            failures++;
        }
        calametra_assert_always(9010, rc == 0, (uint64_t)(rc < 0 ? 255 : rc));
    }

    calametra_assert_reachable(9002, (uint64_t)first.count);
    calametra_setup_complete(0);

    for (uint64_t r = 0; r < rounds; r++) {
        if (drivers.count > 0) {
            size_t idx = (size_t)(calametra_rand_u64() % drivers.count);
            invocations++;
            int rc = run_driver(drivers.paths[idx]);
            if (rc != 0) {
                failures++;
            }
        }
        if (anytime.count > 0 && (calametra_rand_u64() & 1ULL) != 0) {
            size_t idx = (size_t)(calametra_rand_u64() % anytime.count);
            invocations++;
            int rc = run_driver(anytime.paths[idx]);
            if (rc != 0) {
                failures++;
            }
        }
    }

    for (size_t i = 0; i < finally_list.count; i++) {
        invocations++;
        int rc = run_driver(finally_list.paths[i]);
        if (rc != 0) {
            failures++;
        }
        calametra_assert_always(9010, rc == 0, (uint64_t)(rc < 0 ? 255 : rc));
    }

    if (invocations == 0) {
        fprintf(stderr, "calametra-runner: zero drivers executed in %s\n", dir);
        calametra_assert_always(9011, 0, 0);
        if (!skip_finish) {
            calametra_finish(2ULL);
        }
        return 2;
    }

    calametra_assert_reachable(9003, rounds);
    calametra_metric(9020, invocations);
    calametra_metric(9021, failures);

    if (!skip_finish) {
        calametra_finish(failures == 0 ? 0ULL : 1ULL);
    }
    return failures == 0 ? 0 : 1;
}
