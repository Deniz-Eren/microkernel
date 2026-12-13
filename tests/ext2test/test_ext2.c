/**
 * @file     test_ext2.c
 * @brief    Ring 3 /mnt ext2 filesystem and cross-reboot persistence test
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: VER_IPC_0009 VER_LIBC_0075 */

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/blk.h>
#include <sys/ipc.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/vfs.h>
#include <unistd.h>

/* 16 KiB (16 blocks) exercises both direct and single-indirect ext2 blocks. */
#define BIG_FILE_SIZE (16u * 1024u)

static int write_all(int fd, const void *buf, size_t len) {
    const uint8_t *p = (const uint8_t *)buf;
    size_t done = 0u;
    while (done < len) {
        ssize_t n = write(fd, p + done, len - done);
        if (n <= 0) {
            return -1;
        }
        done += (size_t)n;
    }
    return 0;
}

static int read_all(int fd, void *buf, size_t len) {
    uint8_t *p = (uint8_t *)buf;
    size_t done = 0u;
    while (done < len) {
        ssize_t n = read(fd, p + done, len - done);
        if (n <= 0) {
            return -1;
        }
        done += (size_t)n;
    }
    return 0;
}

static void fill_pattern(uint8_t *buf, size_t len, uint32_t gen) {
    for (size_t i = 0; i < len; i++) {
        buf[i] = (uint8_t)((i * 131u + gen * 29u + 17u) & 0xFFu);
    }
}

static int connect_service(const char *path) {
    long ns = OpenConnection(1u, 1u);
    if (ns < 0) {
        return -1;
    }
    name_msg_t q = {0};
    q.type = NAME_MSG_QUERY;
    (void)strlcpy(q.path, path, sizeof(q.path));
    name_reply_t rep = {0};
    long r = SendMsg((int)ns, &q, sizeof(q), &rep, sizeof(rep));
    (void)CloseConnection((int)ns);
    if (r < 0 || rep.err != 0) {
        return -1;
    }
    return (int)OpenConnection(rep.pid, rep.chanid);
}

static int connect_vfs(void) {
    return connect_service("/dev/vfs");
}

static int read_blk_flush_count(int blk_conn, uint32_t *out) {
    blk_req_t req = {0};
    blk_rep_t rep = {0};
    req.op = BLK_OP_INFO;
    long r = SendMsg(blk_conn, &req, offsetof(blk_req_t, data), &rep,
                     offsetof(blk_rep_t, data));
    if (r < 0 || rep.err != 0) {
        return -1;
    }
    *out = rep.flush_count;
    return 0;
}

static int read_fsync_flush_count(int vfs_conn, uint32_t *out) {
    vfs_req_t req = {0};
    vfs_rep_t rep = {0};
    req.op = VFS_OP_STATS;
    if (SendMsg(vfs_conn, &req, sizeof(req), &rep, sizeof(rep)) < 0 ||
        rep.err != 0) {
        return -1;
    }
    *out = (uint32_t)rep.offset;
    return 0;
}

int main(void) {
    struct stat st = {0};
    if (stat("/mnt", &st) != 0 || !S_ISDIR(st.st_mode)) {
        printf("[FAIL] ext2test: /mnt mountpoint missing\n");
        return 1;
    }

    static uint8_t big_w[BIG_FILE_SIZE];
    static uint8_t big_r[BIG_FILE_SIZE];

    /* 1. Check whether persistent files from a previous boot exist on /mnt. */
    uint32_t prev_gen = 0u;
    int cfd = open("/mnt/persist/counter.txt", O_RDONLY);
    if (cfd >= 0) {
        char line[64] = {0};
        ssize_t rn = read(cfd, line, sizeof(line) - 1u);
        (void)close(cfd);
        if (rn > 4 && memcmp(line, "gen=", 4u) == 0) {
            prev_gen = (uint32_t)strtoul(line + 4, NULL, 10);
        }
        int bfd = open("/mnt/persist/big.bin", O_RDONLY);
        if (bfd < 0 || read_all(bfd, big_r, BIG_FILE_SIZE) != 0) {
            if (bfd >= 0) {
                (void)close(bfd);
            }
            printf("[FAIL] ext2test: persistent big.bin read failed\n");
            return 1;
        }
        (void)close(bfd);
        fill_pattern(big_w, BIG_FILE_SIZE, prev_gen);
        if (memcmp(big_w, big_r, BIG_FILE_SIZE) != 0) {
            printf("[FAIL] ext2test: persistent big.bin content mismatch\n");
            return 1;
        }
        /* The fsync marker of the previous boot must hold prev_gen and mode
         * 0640 with zero data loss after the forced reboot. */
        char pbuf[32] = {0};
        int plen = snprintf(pbuf, sizeof(pbuf), "fsync=%u\n", prev_gen);
        int qfd = open("/mnt/persist/fsync.txt", O_RDONLY);
        struct stat qst = {0};
        char pcheck[32] = {0};
        if (qfd < 0 || fstat(qfd, &qst) != 0 ||
            (qst.st_mode & 0777u) != 0640u ||
            read_all(qfd, pcheck, (size_t)plen) != 0 ||
            memcmp(pcheck, pbuf, (size_t)plen) != 0) {
            if (qfd >= 0) {
                (void)close(qfd);
            }
            printf("[FAIL] ext2test: fsync-flushed data/mode lost across"
                   " reboot\n");
            return 1;
        }
        (void)close(qfd);
        printf("[OK] ext2test verified fsync-flushed /mnt file persistence"
               " (gen=%u)\n",
               prev_gen);
        printf("[OK] ext2test verified cross-reboot /mnt file and dir"
               " persistence (gen=%u)\n",
               prev_gen);
    }

    /* 2. Create /mnt/persist (if absent) and write updated persistent files. */
    if (mkdir("/mnt/persist", 0755u) != 0 && errno != EEXIST) {
        printf("[FAIL] ext2test: mkdir /mnt/persist failed (%d)\n", errno);
        return 1;
    }
    uint32_t next_gen = prev_gen + 1u;

    int wfd =
        open("/mnt/persist/counter.txt", O_CREAT | O_WRONLY | O_TRUNC, 0644u);
    if (wfd < 0) {
        printf("[FAIL] ext2test: open counter.txt failed (%d)\n", errno);
        return 1;
    }
    char out[32] = {0};
    int olen = snprintf(out, sizeof(out), "gen=%u\n", next_gen);
    if (olen <= 0 || write_all(wfd, out, (size_t)olen) != 0) {
        (void)close(wfd);
        printf("[FAIL] ext2test: write counter.txt failed\n");
        return 1;
    }
    (void)close(wfd);

    fill_pattern(big_w, BIG_FILE_SIZE, next_gen);
    int bfd = open("/mnt/persist/big.bin", O_CREAT | O_RDWR | O_TRUNC, 0644u);
    if (bfd < 0 || write_all(bfd, big_w, BIG_FILE_SIZE) != 0) {
        if (bfd >= 0) {
            (void)close(bfd);
        }
        printf("[FAIL] ext2test: write 16 KiB big.bin failed\n");
        return 1;
    }
    if (lseek(bfd, 0, SEEK_SET) != 0 ||
        read_all(bfd, big_r, BIG_FILE_SIZE) != 0 ||
        memcmp(big_w, big_r, BIG_FILE_SIZE) != 0) {
        (void)close(bfd);
        printf("[FAIL] ext2test: 16 KiB big.bin readback mismatch\n");
        return 1;
    }
    (void)close(bfd);

    /* 3. Verify ftruncate, rename, EXDEV across filesystems, unlink, rmdir. */
    int sfd =
        open("/mnt/persist/scratch.txt", O_CREAT | O_RDWR | O_TRUNC, 0644u);
    if (sfd < 0 || write_all(sfd, "0123456789abcdef", 16u) != 0 ||
        ftruncate(sfd, 6) != 0 || fstat(sfd, &st) != 0 || st.st_size != 6) {
        if (sfd >= 0) {
            (void)close(sfd);
        }
        printf("[FAIL] ext2test: ftruncate on /mnt failed\n");
        return 1;
    }
    (void)close(sfd);

    if (rename("/mnt/persist/scratch.txt", "/mnt/persist/renamed.txt") != 0) {
        printf("[FAIL] ext2test: rename within /mnt failed\n");
        return 1;
    }
    if (stat("/mnt/persist/scratch.txt", &st) == 0 ||
        stat("/mnt/persist/renamed.txt", &st) != 0 || st.st_size != 6) {
        printf("[FAIL] ext2test: post-rename stat mismatch\n");
        return 1;
    }

    /* Cross-device rename (/mnt -> /tmp) must fail with EXDEV. */
    errno = 0;
    if (rename("/mnt/persist/renamed.txt", "/tmp/xdev.txt") == 0 ||
        errno != EXDEV) {
        printf("[FAIL] ext2test: cross-fs rename did not return EXDEV\n");
        return 1;
    }

    /* Unlinked-while-open persistence on ext2. */
    int ufd = open("/mnt/persist/renamed.txt", O_RDONLY);
    if (ufd < 0 || unlink("/mnt/persist/renamed.txt") != 0) {
        if (ufd >= 0) {
            (void)close(ufd);
        }
        printf("[FAIL] ext2test: unlink renamed.txt failed\n");
        return 1;
    }
    char kept[8] = {0};
    if (read(ufd, kept, 6u) != 6 || memcmp(kept, "012345", 6u) != 0) {
        (void)close(ufd);
        printf("[FAIL] ext2test: unlinked open file read failed\n");
        return 1;
    }
    (void)close(ufd);

    /* Temporary subdirectory create + readdir + rmdir. */
    if (mkdir("/mnt/persist/sub", 0755u) != 0 ||
        rmdir("/mnt/persist/sub") != 0) {
        printf("[FAIL] ext2test: mkdir/rmdir on /mnt failed\n");
        return 1;
    }

    DIR *d = opendir("/mnt/persist");
    int saw_counter = 0;
    int saw_big = 0;
    if (d) {
        struct dirent *de;
        while ((de = readdir(d)) != NULL) {
            if (strcmp(de->d_name, "counter.txt") == 0) {
                saw_counter = 1;
            } else if (strcmp(de->d_name, "big.bin") == 0) {
                saw_big = 1;
            }
        }
        (void)closedir(d);
    }
    if (!saw_counter || !saw_big) {
        printf("[FAIL] ext2test: readdir /mnt/persist missing entries\n");
        return 1;
    }

    /* 4. fsync error paths: EBADF for invalid and closed FDs, EINVAL for
     * non-syncable descriptors such as pipe and FIFO descriptors. */
    errno = 0;
    if (fsync(-1) == 0 || errno != EBADF) {
        printf("[FAIL] ext2test: fsync(-1) did not yield EBADF\n");
        return 1;
    }
    int dead = open("/mnt/persist/counter.txt", O_RDONLY);
    if (dead < 0 || close(dead) != 0) {
        printf("[FAIL] ext2test: close probe failed\n");
        return 1;
    }
    errno = 0;
    if (fsync(dead) == 0 || errno != EBADF) {
        printf("[FAIL] ext2test: fsync(closed) did not yield EBADF\n");
        return 1;
    }
    int pfd[2] = {-1, -1};
    if (pipe(pfd) != 0) {
        printf("[FAIL] ext2test: pipe failed\n");
        return 1;
    }
    errno = 0;
    if (fsync(pfd[0]) == 0 || errno != EINVAL) {
        (void)close(pfd[0]);
        (void)close(pfd[1]);
        printf("[FAIL] ext2test: fsync(pipe) did not yield EINVAL\n");
        return 1;
    }
    (void)close(pfd[0]);
    (void)close(pfd[1]);
    if (mkfifo("/tmp/fsyncprobe.fifo", 0600u) != 0) {
        printf("[FAIL] ext2test: mkfifo fsync probe failed\n");
        return 1;
    }
    int ffd = open("/tmp/fsyncprobe.fifo", O_RDONLY | O_NONBLOCK);
    if (ffd < 0) {
        (void)unlink("/tmp/fsyncprobe.fifo");
        printf("[FAIL] ext2test: open fsyncprobe.fifo failed (%d)\n", errno);
        return 1;
    }
    errno = 0;
    int fr = fsync(ffd);
    int ferr = errno;
    (void)close(ffd);
    (void)unlink("/tmp/fsyncprobe.fifo");
    if (fr == 0 || ferr != EINVAL) {
        printf("[FAIL] ext2test: fsync(fifo) did not yield EINVAL\n");
        return 1;
    }
    int sfd_sock = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sfd_sock < 0) {
        printf("[FAIL] ext2test: socket fsync probe failed\n");
        return 1;
    }
    errno = 0;
    int sr = fsync(sfd_sock);
    int serr = errno;
    (void)close(sfd_sock);
    if (sr == 0 || serr != EINVAL) {
        printf("[FAIL] ext2test: fsync(socket) did not yield EINVAL\n");
        return 1;
    }
    errno = 0;
    if (fsync(STDIN_FILENO) == 0 || errno != EINVAL) {
        printf("[FAIL] ext2test: fsync(tty) did not yield EINVAL\n");
        return 1;
    }
    int nfd = open("/dev/null", O_RDONLY);
    if (nfd < 0) {
        printf("[FAIL] ext2test: open /dev/null failed\n");
        return 1;
    }
    errno = 0;
    int nr = fsync(nfd);
    int nerr = errno;
    (void)close(nfd);
    if (nr == 0 || nerr != EINVAL) {
        printf("[FAIL] ext2test: fsync(/dev/null) did not yield EINVAL\n");
        return 1;
    }

    /* 5. fsync success on ramfs and bootfs without advancing blkdrv flush. */
    int blk_conn = connect_service("/dev/blk");
    uint32_t blk_f0 = 0u;
    uint32_t blk_f1 = 0u;
    if (blk_conn < 0 || read_blk_flush_count(blk_conn, &blk_f0) != 0) {
        if (blk_conn >= 0) {
            (void)CloseConnection(blk_conn);
        }
        printf("[FAIL] ext2test: /dev/blk flush counter read failed\n");
        return 1;
    }
    int rfd = open("/tmp/fsyncprobe.txt", O_CREAT | O_WRONLY | O_TRUNC, 0600u);
    if (rfd < 0 || write_all(rfd, "ramfs", 5u) != 0 || fsync(rfd) != 0) {
        if (rfd >= 0) {
            (void)close(rfd);
        }
        (void)unlink("/tmp/fsyncprobe.txt");
        (void)CloseConnection(blk_conn);
        printf("[FAIL] ext2test: fsync on ramfs file failed\n");
        return 1;
    }
    (void)close(rfd);
    (void)unlink("/tmp/fsyncprobe.txt");
    int bffd = open("/boot/sh", O_RDONLY);
    int bdfd = open("/boot", O_RDONLY | O_DIRECTORY);
    if (bffd < 0 || fsync(bffd) != 0 || bdfd < 0 || fsync(bdfd) != 0) {
        if (bffd >= 0) {
            (void)close(bffd);
        }
        if (bdfd >= 0) {
            (void)close(bdfd);
        }
        (void)CloseConnection(blk_conn);
        printf("[FAIL] ext2test: fsync on bootfs failed\n");
        return 1;
    }
    (void)close(bffd);
    (void)close(bdfd);
    if (read_blk_flush_count(blk_conn, &blk_f1) != 0 || blk_f1 != blk_f0) {
        (void)CloseConnection(blk_conn);
        printf(
            "[FAIL] ext2test: non-ext2 fsync unexpectedly flushed /dev/blk\n");
        return 1;
    }

    /* 6. Editor-style atomic save: write temp file, fchmod to 0640, fsync(fd),
     * close, rename to fsync.txt, and fsync(parent dir). On a later boot both
     * the marker bytes and 0640 permissions must survive. */
    int yfd =
        open("/mnt/persist/fsync.tmp", O_CREAT | O_WRONLY | O_TRUNC, 0600u);
    if (yfd < 0) {
        (void)CloseConnection(blk_conn);
        printf("[FAIL] ext2test: open fsync.tmp failed (%d)\n", errno);
        return 1;
    }
    char ybuf[32] = {0};
    int ylen = snprintf(ybuf, sizeof(ybuf), "fsync=%u\n", next_gen);
    if (ylen <= 0 || write_all(yfd, ybuf, (size_t)ylen) != 0 ||
        fchmod(yfd, 0640u) != 0 || fsync(yfd) != 0) {
        (void)close(yfd);
        (void)unlink("/mnt/persist/fsync.tmp");
        (void)CloseConnection(blk_conn);
        printf("[FAIL] ext2test: write/fchmod/fsync fsync.tmp failed\n");
        return 1;
    }
    (void)close(yfd);
    if (rename("/mnt/persist/fsync.tmp", "/mnt/persist/fsync.txt") != 0) {
        (void)unlink("/mnt/persist/fsync.tmp");
        (void)CloseConnection(blk_conn);
        printf("[FAIL] ext2test: rename fsync.tmp failed\n");
        return 1;
    }
    int dfd = open("/mnt/persist", O_RDONLY | O_DIRECTORY);
    if (dfd < 0 || fsync(dfd) != 0) {
        if (dfd >= 0) {
            (void)close(dfd);
        }
        (void)CloseConnection(blk_conn);
        printf("[FAIL] ext2test: fsync on ext2 directory failed\n");
        return 1;
    }
    (void)close(dfd);
    char ycheck[32] = {0};
    struct stat yst = {0};
    int vfd = open("/mnt/persist/fsync.txt", O_RDONLY);
    if (vfd < 0 || fstat(vfd, &yst) != 0 || (yst.st_mode & 0777u) != 0640u ||
        read_all(vfd, ycheck, (size_t)ylen) != 0 ||
        memcmp(ycheck, ybuf, (size_t)ylen) != 0) {
        if (vfd >= 0) {
            (void)close(vfd);
        }
        (void)CloseConnection(blk_conn);
        printf("[FAIL] ext2test: fsync.txt readback/mode mismatch\n");
        return 1;
    }
    (void)close(vfd);

    /* Both the vfsserv ext2 flush counter and the blkdrv BLK_OP_FLUSH counter
     * must advance by 1 on an ext2 fsync. */
    int vfs_conn = connect_vfs();
    uint32_t flush_before = 0u;
    uint32_t flush_after = 0u;
    uint32_t blk_before = 0u;
    uint32_t blk_after = 0u;
    if (vfs_conn < 0 || read_fsync_flush_count(vfs_conn, &flush_before) != 0 ||
        read_blk_flush_count(blk_conn, &blk_before) != 0) {
        if (vfs_conn >= 0) {
            (void)CloseConnection(vfs_conn);
        }
        (void)CloseConnection(blk_conn);
        printf("[FAIL] ext2test: fsync counter read failed\n");
        return 1;
    }
    vfd = open("/mnt/persist/fsync.txt", O_RDONLY);
    if (vfd < 0 || fsync(vfd) != 0) {
        if (vfd >= 0) {
            (void)close(vfd);
        }
        (void)CloseConnection(vfs_conn);
        (void)CloseConnection(blk_conn);
        printf("[FAIL] ext2test: second fsync of fsync.txt failed\n");
        return 1;
    }
    (void)close(vfd);
    if (read_fsync_flush_count(vfs_conn, &flush_after) != 0 ||
        flush_after != flush_before + 1u ||
        read_blk_flush_count(blk_conn, &blk_after) != 0 ||
        blk_after != blk_before + 1u) {
        (void)CloseConnection(vfs_conn);
        (void)CloseConnection(blk_conn);
        printf("[FAIL] ext2test: fsync flush counters did not advance"
               " (vfs %u->%u, blk %u->%u)\n",
               flush_before, flush_after, blk_before, blk_after);
        return 1;
    }
    (void)CloseConnection(vfs_conn);
    (void)CloseConnection(blk_conn);

    printf("[OK] ext2test fsync error paths, ramfs, directory, and ext2 file"
           " flush verified (gen=%u)\n",
           next_gen);
    printf("[OK] ext2test /mnt create, multi-block write/read, truncate,"
           " rename, and unlink verified (gen=%u)\n",
           next_gen);
    return 0;
}
