/*
 * calametra-sdk — Minimal static guest CLI for the System Runtime Guest SDK.
 *
 * Usage:
 *   calametra-sdk setup-complete [flags]
 *   calametra-sdk always <id> <cond> [detail]
 *   calametra-sdk sometimes <id> <cond> [detail]
 *   calametra-sdk reachable <id> [detail]
 *   calametra-sdk rand [max]
 *   calametra-sdk metric <id> <value>
 *   calametra-sdk finish [code]
 *
 * Build (static Linux guest binary):
 *   gcc -O2 -static -Wall -Wextra -Werror -o calametra-sdk calametra_sdk_cli.c
 * Build (local laptop test stub):
 *   gcc -O2 -Wall -Wextra -Werror -DCALAMETRA_SDK_LOCAL_STUB -o calametra-sdk-local calametra_sdk_cli.c
 */

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "calametra_guest.h"

static int parse_u64(const char *s, uint64_t *out) {
    if (!s || !*s) {
        return -1;
    }
    /* Reject leading whitespace, '-', or '+' so negative numbers never wrap via strtoull (L2). */
    if (s[0] < '0' || s[0] > '9') {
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

static int parse_u32(const char *s, uint32_t *out) {
    uint64_t v = 0;
    if (parse_u64(s, &v) != 0 || v > 0xffffffffULL) {
        return -1;
    }
    *out = (uint32_t)v;
    return 0;
}

static void usage(void) {
    fprintf(stderr,
            "Usage:\n"
            "  calametra-sdk setup-complete [flags]\n"
            "  calametra-sdk always <id> <cond> [detail]\n"
            "  calametra-sdk sometimes <id> <cond> [detail]\n"
            "  calametra-sdk reachable <id> [detail]\n"
            "  calametra-sdk rand [max]\n"
            "  calametra-sdk metric <id> <value>\n"
            "  calametra-sdk finish [code]\n");
}

int main(int argc, char **argv) {
    if (argc < 2) {
        usage();
        return 2;
    }
    const char *cmd = argv[1];

    if (strcmp(cmd, "setup-complete") == 0) {
        if (argc > 3) {
            usage();
            return 2;
        }
        uint64_t flags = 0;
        if (argc == 3 && parse_u64(argv[2], &flags) != 0) {
            fprintf(stderr, "invalid flags: %s\n", argv[2]);
            return 2;
        }
        return (int)calametra_setup_complete(flags);
    }

    if (strcmp(cmd, "always") == 0) {
        if (argc < 4 || argc > 5) {
            usage();
            return 2;
        }
        uint32_t id = 0;
        uint64_t cond = 0, detail = 0;
        if (parse_u32(argv[2], &id) != 0 || parse_u64(argv[3], &cond) != 0 ||
            (argc == 5 && parse_u64(argv[4], &detail) != 0)) {
            fprintf(stderr, "invalid arguments to always\n");
            return 2;
        }
        uint64_t rc = calametra_assert_always(id, cond, detail);
        return rc == 0 ? 0 : 1;
    }

    if (strcmp(cmd, "sometimes") == 0) {
        if (argc < 4 || argc > 5) {
            usage();
            return 2;
        }
        uint32_t id = 0;
        uint64_t cond = 0, detail = 0;
        if (parse_u32(argv[2], &id) != 0 || parse_u64(argv[3], &cond) != 0 ||
            (argc == 5 && parse_u64(argv[4], &detail) != 0)) {
            fprintf(stderr, "invalid arguments to sometimes\n");
            return 2;
        }
        calametra_assert_sometimes(id, cond, detail);
        return 0;
    }

    if (strcmp(cmd, "reachable") == 0) {
        if (argc < 3 || argc > 4) {
            usage();
            return 2;
        }
        uint32_t id = 0;
        uint64_t detail = 0;
        if (parse_u32(argv[2], &id) != 0 ||
            (argc == 4 && parse_u64(argv[3], &detail) != 0)) {
            fprintf(stderr, "invalid arguments to reachable\n");
            return 2;
        }
        calametra_assert_reachable(id, detail);
        return 0;
    }

    if (strcmp(cmd, "rand") == 0) {
        if (argc > 3) {
            usage();
            return 2;
        }
        uint64_t max = 0;
        if (argc == 3 && parse_u64(argv[2], &max) != 0) {
            fprintf(stderr, "invalid max: %s\n", argv[2]);
            return 2;
        }
        uint64_t val = calametra_rand_u64();
        if (max > 0) {
            val = val % max;
        }
        printf("%" PRIu64 "\n", val);
        return 0;
    }

    if (strcmp(cmd, "metric") == 0) {
        if (argc != 4) {
            usage();
            return 2;
        }
        uint32_t id = 0;
        uint64_t value = 0;
        if (parse_u32(argv[2], &id) != 0 || parse_u64(argv[3], &value) != 0) {
            fprintf(stderr, "invalid arguments to metric\n");
            return 2;
        }
        calametra_metric(id, value);
        return 0;
    }

    if (strcmp(cmd, "finish") == 0) {
        if (argc > 3) {
            usage();
            return 2;
        }
        uint64_t code = 0;
        if (argc == 3 && parse_u64(argv[2], &code) != 0) {
            fprintf(stderr, "invalid code: %s\n", argv[2]);
            return 2;
        }
        calametra_finish(code);
        return (int)code;
    }

    usage();
    return 2;
}
