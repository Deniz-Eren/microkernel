/**
 * @file     tail.c
 * @brief    Ring 3 tail utility targeting POSIX.1-2024 XCU (-c, -f, -n)
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <errno.h>
#include <fcntl.h>
#include <locale.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

/* need:: COMP_LIBC_0020 */

#define TAIL_POLL_NS 20000000L /* 20 ms poll delay between reads in -f mode */
#define TAIL_IO_BUF 4096u

/* usage() writes the usage diagnostic to stderr. */
static void usage(void) {
    (void)fprintf(stderr,
                  "tail: usage: tail [-f] [-c number | -n number] [file]\n");
}

/*
 * write_all() writes every byte of buf to fd and retries partial writes. It
 * gives 0 on success and -1 on a write error.
 */
static int write_all(int fd, const uint8_t *buf, size_t len) {
    size_t off = 0u;
    while (off < len) {
        ssize_t w = write(fd, buf + off, len - off);
        if (w > 0) {
            off += (size_t)w;
        } else if (w < 0 && errno == EINTR) {
            continue;
        } else {
            return -1;
        }
    }
    return 0;
}

/*
 * parse_number() reads a count with an optional leading '+' or '-' and one or
 * more ASCII digits. It sets *from_start for '+' and gives 0 on success. It
 * gives -1 on any invalid form or on overflow.
 */
static int parse_number(const char *s, int *from_start, size_t *out) {
    const char *p = s;
    *from_start = 0;
    if (*p == '+' || *p == '-') {
        *from_start = (*p == '+');
        p++;
    }
    if (*p == '\0') {
        return -1;
    }
    for (const char *q = p; *q != '\0'; q++) {
        if (*q < '0' || *q > '9') {
            return -1;
        }
    }
    errno = 0;
    unsigned long long v = strtoull(p, NULL, 10);
    if (errno == ERANGE || v > (unsigned long long)SIZE_MAX) {
        return -1;
    }
    *out = (size_t)v;
    return 0;
}

/*
 * read_all_fd() reads all of fd into a new buffer. It guards buffer growth
 * against size_t overflow. It gives 0 on success and -1 on a read error or on
 * an allocation failure.
 */
static int read_all_fd(int fd, uint8_t **buf_out, size_t *len_out) {
    size_t cap = 4096u;
    size_t len = 0u;
    uint8_t *buf = (uint8_t *)malloc(cap);
    if (!buf) {
        return -1;
    }
    for (;;) {
        if (len == cap) {
            if (cap > SIZE_MAX / 2u) {
                free(buf);
                return -1;
            }
            uint8_t *nb = (uint8_t *)realloc(buf, cap * 2u);
            if (!nb) {
                free(buf);
                return -1;
            }
            buf = nb;
            cap *= 2u;
        }
        ssize_t got = read(fd, buf + len, cap - len);
        if (got < 0) {
            if (errno == EINTR) {
                continue;
            }
            free(buf);
            return -1;
        }
        if (got == 0) {
            break;
        }
        len += (size_t)got;
    }
    *buf_out = buf;
    *len_out = len;
    return 0;
}

/*
 * find_start() gives the start offset of the tail region for a count that reads
 * from the end of a buffer of len bytes. A line count treats a final partial
 * line as a line and skips one trailing newline.
 */
static size_t find_start(const uint8_t *buf, size_t len, int byte_mode,
                         size_t count) {
    if (byte_mode != 0) {
        return (count < len) ? (len - count) : 0u;
    }
    if (count == 0u) {
        return len;
    }
    size_t pos = len;
    if (pos > 0u && buf[pos - 1u] == '\n') {
        pos--;
    }
    size_t lines = 0u;
    while (pos > 0u) {
        if (buf[pos - 1u] == '\n') {
            lines++;
            if (lines == count) {
                break;
            }
        }
        pos--;
    }
    return pos;
}

/*
 * stream_from_start() copies input from line or byte +N onward and streams the
 * rest directly without buffering the whole input. It gives 0 on success, -1 on
 * a read error, and 1 on a write error.
 */
static int stream_from_start(int fd, int byte_mode, size_t count) {
    uint8_t buf[TAIL_IO_BUF];
    size_t skip = (count > 0u) ? (count - 1u) : 0u;
    int copying = 0;
    for (;;) {
        ssize_t got = read(fd, buf, sizeof(buf));
        if (got < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (got == 0) {
            break;
        }
        size_t off = 0u;
        if (byte_mode != 0) {
            if ((size_t)got <= skip) {
                off = (size_t)got;
                skip -= (size_t)got;
                copying = (skip == 0u);
            } else {
                off = skip;
                skip = 0u;
                copying = 1;
            }
        } else {
            while (off < (size_t)got && skip > 0u) {
                if (buf[off] == '\n') {
                    skip--;
                }
                off++;
            }
            copying = (skip == 0u);
        }
        if (copying != 0 &&
            write_all(STDOUT_FILENO, buf + off, (size_t)got - off) != 0) {
            return 1;
        }
    }
    return 0;
}

/*
 * follow_stream() polls fd and copies each appended byte block to stdout. It
 * gives 0 on success, -1 on a read error, and 1 on a write error.
 */
static int follow_stream(int fd) {
    uint8_t buf[TAIL_IO_BUF];
    for (;;) {
        ssize_t got = read(fd, buf, sizeof(buf));
        if (got < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (got == 0) {
            struct timespec ts = {.tv_sec = 0, .tv_nsec = TAIL_POLL_NS};
            (void)nanosleep(&ts, NULL);
            continue;
        }
        if (write_all(STDOUT_FILENO, buf, (size_t)got) != 0) {
            return 1;
        }
    }
}

/*
 * main() writes the last lines or bytes of its input and optionally follows
 * appended data. The -n option counts lines and the -c option counts bytes. The
 * default count is the last 10 lines and the last -c or -n option wins. One
 * file operand selects the input file and a - operand selects stdin. An option,
 * count, operand, read, or write error gives status 1.
 */
int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    int byte_mode = 0;
    int from_start = 0;
    int follow = 0;
    size_t count = 10u;
    opterr = 0;
    int opt;
    while ((opt = getopt(argc, argv, "c:fn:")) != -1) {
        if (opt == 'f') {
            follow = 1;
            continue;
        }
        if (opt != 'c' && opt != 'n') {
            usage();
            return 1;
        }
        int fs = 0;
        size_t v = 0u;
        if (parse_number(optarg, &fs, &v) != 0) {
            usage();
            return 1;
        }
        byte_mode = (opt == 'c');
        from_start = fs;
        count = v;
    }
    if ((argc - optind) > 1) {
        usage();
        return 1;
    }
    const char *path = (optind < argc) ? argv[optind] : NULL;
    int named = (path != NULL && strcmp(path, "-") != 0);
    int fd = named ? open(path, O_RDONLY | O_CLOEXEC) : STDIN_FILENO;
    if (named && fd < 0) {
        perror(path);
        return 1;
    }
    int rc = 0;
    if (from_start != 0) {
        int st = stream_from_start(fd, byte_mode, count);
        if (st < 0) {
            perror(named ? path : "stdin");
            rc = 1;
        } else if (st > 0) {
            perror("stdout");
            rc = 1;
        }
    } else {
        uint8_t *buf = NULL;
        size_t len = 0u;
        if (read_all_fd(fd, &buf, &len) != 0) {
            perror(named ? path : "stdin");
            rc = 1;
        } else {
            size_t start = find_start(buf, len, byte_mode, count);
            if (start < len &&
                write_all(STDOUT_FILENO, buf + start, len - start) != 0) {
                perror("stdout");
                rc = 1;
            }
            free(buf);
        }
    }
    /*
     * With -f, follow a regular file or a named FIFO. With no file operand and
     * stdin on a pipe, ignore -f and exit 0 per POSIX.1-2024.
     */
    if (follow != 0 && rc == 0) {
        struct stat stb;
        if (fstat(fd, &stb) == 0 &&
            (S_ISREG(stb.st_mode) || (S_ISFIFO(stb.st_mode) && named))) {
            int st = follow_stream(fd);
            if (st < 0) {
                perror(named ? path : "stdin");
                rc = 1;
            } else if (st > 0) {
                perror("stdout");
                rc = 1;
            }
        }
    }
    if (named) {
        (void)close(fd);
    }
    return rc;
}
