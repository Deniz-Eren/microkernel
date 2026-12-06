/**
 * @file     cksum.c
 * @brief    Ring 3 cksum utility targeting POSIX.1-2024 XCU CRC-32
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <locale.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* need:: COMP_LIBC_0020 */

static uint32_t g_crc_tab[256];

static void init_crc_table(void) {
    for (uint32_t i = 0u; i < 256u; i++) {
        uint32_t c = i << 24;
        for (int b = 0; b < 8; b++) {
            c = (c & 0x80000000u) ? ((c << 1) ^ 0x04C11DB7u) : (c << 1);
        }
        g_crc_tab[i] = c;
    }
}

/* cksum_stream() reads one stream, computes the POSIX CRC-32, and prints the
 * checksum, octet count, and optional pathname. It returns -1 on read error. */
static int cksum_stream(FILE *fp, const char *name) {
    uint32_t crc = 0u;
    uint64_t len = 0ULL;
    unsigned char buf[1024];
    for (;;) {
        size_t got = fread(buf, 1u, sizeof(buf), fp);
        for (size_t i = 0u; i < got; i++) {
            crc = (crc << 8) ^ g_crc_tab[((crc >> 24) ^ buf[i]) & 0xFFu];
        }
        len += got;
        if (got == 0u) {
            break;
        }
    }
    if (ferror(fp)) {
        return -1;
    }
    for (uint64_t rem = len; rem > 0ULL; rem >>= 8) {
        uint32_t b = (uint32_t)(rem & 0xFFu);
        crc = (crc << 8) ^ g_crc_tab[((crc >> 24) ^ b) & 0xFFu];
    }
    crc = ~crc;
    if (name) {
        (void)printf("%u %llu %s\n", crc, (unsigned long long)len, name);
    } else {
        (void)printf("%u %llu\n", crc, (unsigned long long)len);
    }
    return 0;
}

/*
 * main() computes a CRC-32 and octet count for each file operand. A leading --
 * argument ends option processing and cksum defines no other options. A -
 * operand selects stdin and prints - as the pathname. Without file operands it
 * reads stdin and omits the pathname. Open, read, and stdout write errors give
 * status 1, and success gives status 0.
 */
int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    init_crc_table();
    int idx = 1;
    if (idx < argc && strcmp(argv[idx], "--") == 0) {
        idx++;
    }
    if (idx >= argc) {
        int r = 0;
        if (cksum_stream(stdin, NULL) != 0) {
            perror("cksum");
            r = 1;
        }
        if (ferror(stdout) != 0 || fflush(stdout) != 0) {
            r = 1;
        }
        return r;
    }
    int rc = 0;
    for (; idx < argc; idx++) {
        const char *name = argv[idx];
        FILE *fp = (strcmp(name, "-") == 0) ? stdin : fopen(name, "rb");
        if (!fp) {
            perror(name);
            rc = 1;
            continue;
        }
        if (cksum_stream(fp, name) != 0) {
            perror(name);
            rc = 1;
        }
        if (fp != stdin) {
            (void)fclose(fp);
        }
    }
    if (ferror(stdout) != 0 || fflush(stdout) != 0) {
        rc = 1;
    }
    return rc;
}
