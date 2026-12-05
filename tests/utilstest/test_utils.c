/**
 * @file     test_utils.c
 * @brief    QEMU test for POSIX.1-2024 Base headers and standard C utilities
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <cpio.h>
#include <dirent.h>
#include <dlfcn.h>
#include <endian.h>
#include <errno.h>
#include <fcntl.h>
#include <float.h>
#include <fnmatch.h>
#include <glob.h>
#include <grp.h>
#include <iconv.h>
#include <iso646.h>
#include <langinfo.h>
#include <libintl.h>
#include <limits.h>
#include <locale.h>
#include <monetary.h>
#include <netdb.h>
#include <netinet/in.h>
#include <nl_types.h>
#include <pwd.h>
#include <regex.h>
#include <sched.h>
#include <setjmp.h>
#include <signal.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdnoreturn.h>
#include <string.h>
#include <sys/proc.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/time.h>
#include <sys/uio.h>
#include <syslog.h>
#include <sys/times.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <tar.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#include <wordexp.h>

/* need:: VER_LIBC_0008 VER_LIBC_0015 VER_LIBC_0016 VER_LIBC_0017 */
/* need:: VER_PROC_0008 VER_PROC_0009 VER_PROC_0010 VER_IPC_0010 */
/* need:: VER_IPC_0013 VER_LIBC_0029 VER_LIBC_0038 VER_LIBC_0041 */

static volatile sig_atomic_t g_alrm_hits;
static int g_atexit_pipe_w = -1;

static void alrm_handler(int sig) {
    (void)sig;
    g_alrm_hits++;
}

static void atexit_a(void) {
    if (g_atexit_pipe_w >= 0) {
        (void)write(g_atexit_pipe_w, "A", 1u);
    }
}

static void atexit_nested(void) {
    if (g_atexit_pipe_w >= 0) {
        (void)write(g_atexit_pipe_w, "N", 1u);
    }
}

static void atexit_b(void) {
    if (g_atexit_pipe_w >= 0) {
        (void)write(g_atexit_pipe_w, "B", 1u);
    }
    (void)atexit(atexit_nested);
}

static void atexit_c(void) {
    if (g_atexit_pipe_w >= 0) {
        (void)write(g_atexit_pipe_w, "C", 1u);
    }
}

static int cmp_int(const void *a, const void *b) {
    int va = *(const int *)a;
    int vb = *(const int *)b;
    return (va > vb) - (va < vb);
}

static int test_uname_endian_sched_times(void) {
    struct utsname u;
    errno = 0;
    if (uname(NULL) != -1 || errno != EFAULT) {
        printf("[FAIL] uname(NULL) expected EFAULT got %d\n", errno);
        return -1;
    }
    /* uname reports the per-architecture machine from the arch cpu header:
     * x86_64 on the PC build and aarch64 on the arm64 build. */
    if (uname(&u) != 0 || strcmp(u.sysname, "Microkernel") != 0 ||
        u.machine[0] == '\0' || u.release[0] == '\0') {
        printf("[FAIL] uname fields invalid\n");
        return -1;
    }

    if (BYTE_ORDER != LITTLE_ENDIAN || htobe16(0x1234u) != 0x3412u ||
        be16toh(0x3412u) != 0x1234u || htole16(0x1234u) != 0x1234u ||
        le16toh(0x1234u) != 0x1234u || htobe32(0x12345678u) != 0x78563412u ||
        be32toh(0x78563412u) != 0x12345678u ||
        htole32(0x12345678u) != 0x12345678u ||
        le32toh(0x12345678u) != 0x12345678u ||
        htobe64(0x0123456789ABCDEFULL) != 0xEFCDAB8967452301ULL ||
        be64toh(0xEFCDAB8967452301ULL) != 0x0123456789ABCDEFULL ||
        htole64(0x0123456789ABCDEFULL) != 0x0123456789ABCDEFULL ||
        le64toh(0x0123456789ABCDEFULL) != 0x0123456789ABCDEFULL) {
        printf("[FAIL] endian.h conversions failed\n");
        return -1;
    }

    if (sched_yield() != 0) {
        printf("[FAIL] sched_yield failed\n");
        return -1;
    }

    struct tms t1 = {0};
    struct tms t2 = {0};
    errno = 0;
    if (times(NULL) != (clock_t)-1 || errno != EFAULT) {
        printf("[FAIL] times(NULL) expected EFAULT got %d\n", errno);
        return -1;
    }
    clock_t c1 = times(&t1);
    struct timespec slp = {.tv_sec = 0, .tv_nsec = 15000000L};
    (void)clock_nanosleep(CLOCK_MONOTONIC, 0, &slp, NULL);
    clock_t c2 = times(&t2);
    if (c1 == (clock_t)-1 || c2 == (clock_t)-1 || c2 <= c1) {
        printf("[FAIL] times() did not advance (%ld -> %ld)\n", (long)c1,
               (long)c2);
        return -1;
    }

    printf("[OK] uname, endian.h, sched_yield, and times verified\n");
    return 0;
}

static void jump_helper(jmp_buf env, int code) {
    longjmp(env, code);
}

static void sigjump_helper(sigjmp_buf env, int code) {
    siglongjmp(env, code);
}

static int test_setjmp_and_sigsetjmp(void) {
    jmp_buf env;
    volatile int step = 0;
    volatile int kept = 0x1357;
    int r = setjmp(env);
    if (r == 0) {
        step = 1;
        jump_helper(env, 0); /* val=0 must become 1 */
    }
    if (step == 1) {
        if (r != 1 || kept != 0x1357) {
            printf("[FAIL] longjmp(0) expected 1 got %d\n", r);
            return -1;
        }
        step = 2;
        jump_helper(env, 42);
    }
    if (step != 2 || r != 42 || kept != 0x1357) {
        printf("[FAIL] longjmp(42) expected 42 got %d\n", r);
        return -1;
    }

    /* sigsetjmp(savemask=1) must restore signal mask across siglongjmp. */
    sigset_t blk, cur;
    sigemptyset(&blk);
    sigaddset(&blk, SIGUSR1);
    (void)sigprocmask(SIG_UNBLOCK, &blk, NULL);

    sigjmp_buf senv;
    int sr = sigsetjmp(senv, 1);
    if (sr == 0) {
        (void)sigprocmask(SIG_BLOCK, &blk, NULL);
        sigjump_helper(senv, 7);
    }
    sigemptyset(&cur);
    (void)sigprocmask(SIG_SETMASK, NULL, &cur);
    if (sr != 7 || sigismember(&cur, SIGUSR1) != 0) {
        printf("[FAIL] siglongjmp(savemask=1) did not restore mask\n");
        return -1;
    }

    /* sigsetjmp(savemask=0) leaves the modified signal mask intact. */
    sigjmp_buf senv0;
    int sr0 = sigsetjmp(senv0, 0);
    if (sr0 == 0) {
        (void)sigprocmask(SIG_BLOCK, &blk, NULL);
        sigjump_helper(senv0, 9);
    }
    sigemptyset(&cur);
    (void)sigprocmask(SIG_SETMASK, NULL, &cur);
    (void)sigprocmask(SIG_UNBLOCK, &blk, NULL);
    if (sr0 != 9 || sigismember(&cur, SIGUSR1) != 1) {
        printf("[FAIL] siglongjmp(savemask=0) unexpectedly changed mask\n");
        return -1;
    }

    printf("[OK] setjmp/longjmp and sigsetjmp/siglongjmp signal masks "
           "verified\n");
    return 0;
}

static int test_fnmatch_suite(void) {
    if (fnmatch("*.c", "main.c", 0) != 0 ||
        fnmatch("*.c", "main.h", 0) != FNM_NOMATCH ||
        fnmatch("a?c", "abc", 0) != 0 ||
        fnmatch("a?c", "ac", 0) != FNM_NOMATCH ||
        fnmatch("a*b", "a/b", FNM_PATHNAME) != FNM_NOMATCH ||
        fnmatch("a*b", "a/b", 0) != 0 ||
        fnmatch("*.txt", ".secret.txt", FNM_PERIOD) != FNM_NOMATCH ||
        fnmatch(".*.txt", ".secret.txt", FNM_PERIOD) != 0 ||
        fnmatch("a/*.txt", "a/.hid.txt", FNM_PATHNAME | FNM_PERIOD) !=
            FNM_NOMATCH ||
        fnmatch("[a-z][!0-9][[:digit:]]", "k_7", 0) != 0 ||
        fnmatch("[a-z][!0-9][[:digit:]]", "k57", 0) != FNM_NOMATCH ||
        fnmatch("FOO*.C", "foobar.c", FNM_IGNORECASE) != 0 ||
        fnmatch("FOO*.C", "foobar.c", 0) != FNM_NOMATCH ||
        fnmatch("a\\*b", "a*b", 0) != 0 ||
        fnmatch("a\\*b", "a\\xb", FNM_NOESCAPE) != 0 ||
        fnmatch("[abc", "[abc", 0) != 0) {
        printf("[FAIL] fnmatch cases failed\n");
        return -1;
    }

    printf("[OK] fnmatch wildcards, classes, FNM_PATHNAME/PERIOD/IGNORECASE "
           "verified\n");
    return 0;
}

static int test_atexit_qsort_bsearch_strto_getopt(void) {
    /* 1. atexit LIFO + nested registration, and _Exit skipping handlers. */
    int pfd[2] = {-1, -1};
    if (pipe2(pfd, O_CLOEXEC) != 0) {
        printf("[FAIL] atexit pipe2 failed\n");
        return -1;
    }
    pid_t pid = fork();
    if (pid < 0) {
        close(pfd[0]);
        close(pfd[1]);
        return -1;
    }
    if (pid == 0) {
        close(pfd[0]);
        g_atexit_pipe_w = pfd[1];
        (void)atexit(atexit_a);
        (void)atexit(atexit_b);
        (void)atexit(atexit_c);
        exit(0);
    }
    close(pfd[1]);
    char seq[8] = {0};
    ssize_t n = 0;
    while (n < (ssize_t)(sizeof(seq) - 1u)) {
        ssize_t got =
            read(pfd[0], seq + n, (size_t)(sizeof(seq) - 1u) - (size_t)n);
        if (got <= 0) {
            break;
        }
        n += got;
    }
    close(pfd[0]);
    int st = 0;
    if (waitpid(pid, &st, 0) != pid || !WIFEXITED(st) || WEXITSTATUS(st) != 0 ||
        n != 4 || strcmp(seq, "CBNA") != 0) {
        printf("[FAIL] atexit expected 'CBNA' got '%s' (n=%ld)\n", seq,
               (long)n);
        return -1;
    }

    int pfd2[2] = {-1, -1};
    if (pipe2(pfd2, O_CLOEXEC) != 0) {
        return -1;
    }
    pid_t pid2 = fork();
    if (pid2 < 0) {
        close(pfd2[0]);
        close(pfd2[1]);
        return -1;
    }
    if (pid2 == 0) {
        close(pfd2[0]);
        g_atexit_pipe_w = pfd2[1];
        (void)atexit(atexit_a);
        _Exit(0);
    }
    close(pfd2[1]);
    char seq2[8] = {0};
    ssize_t n2 = read(pfd2[0], seq2, sizeof(seq2) - 1u);
    close(pfd2[0]);
    if (waitpid(pid2, &st, 0) != pid2 || n2 != 0) {
        printf("[FAIL] _Exit ran atexit handler (n2=%ld)\n", (long)n2);
        return -1;
    }

    /* 2. qsort and bsearch. */
    int arr[10] = {9, -3, 4, 4, 0, 12, -100, 7, 1, 4};
    qsort(arr, 10u, sizeof(arr[0]), cmp_int);
    for (size_t i = 1u; i < 10u; i++) {
        if (arr[i - 1u] > arr[i]) {
            printf("[FAIL] qsort output not sorted\n");
            return -1;
        }
    }
    int key_hit = 7;
    int key_miss = 5;
    int *found = (int *)bsearch(&key_hit, arr, 10u, sizeof(arr[0]), cmp_int);
    int *miss = (int *)bsearch(&key_miss, arr, 10u, sizeof(arr[0]), cmp_int);
    if (!found || *found != 7 || miss != NULL) {
        printf("[FAIL] bsearch lookup failed\n");
        return -1;
    }

    /* 3. strtol and strtoul edge cases. */
    char *end = NULL;
    errno = 0;
    long v1 = strtol("  -0x1aZ", &end, 0);
    if (v1 != -26L || !end || *end != 'Z' || errno != 0) {
        printf("[FAIL] strtol hex failed\n");
        return -1;
    }
    errno = 0;
    unsigned long v2 = strtoul("0777!", &end, 0);
    if (v2 != 0777UL || !end || *end != '!' || errno != 0) {
        printf("[FAIL] strtoul octal failed\n");
        return -1;
    }
    errno = 0;
    long v3 = strtol("0x", &end, 0);
    if (v3 != 0L || !end || *end != 'x') {
        printf("[FAIL] strtol '0x' edge failed\n");
        return -1;
    }
    errno = 0;
    long ovf = strtol("999999999999999999999999", &end, 10);
    if (ovf != LONG_MAX || errno != ERANGE) {
        printf("[FAIL] strtol overflow expected ERANGE got %d\n", errno);
        return -1;
    }
    errno = 0;
    (void)strtol("10", &end, 1);
    if (errno != EINVAL) {
        printf("[FAIL] strtol base=1 expected EINVAL got %d\n", errno);
        return -1;
    }

    /* 4. getopt bundled options, arguments, --, and error modes. */
    char *av[] = {"prog", "-ab", "-fval", "-o", "out.txt", "--", "-x", NULL};
    int ac = 7;
    opterr = 0;
    optind = 1;
    int seen_a = 0;
    int seen_b = 0;
    const char *fval = NULL;
    const char *oval = NULL;
    int c;
    while ((c = getopt(ac, av, ":abf:o:")) != -1) {
        if (c == 'a') {
            seen_a++;
        } else if (c == 'b') {
            seen_b++;
        } else if (c == 'f') {
            fval = optarg;
        } else if (c == 'o') {
            oval = optarg;
        } else {
            printf("[FAIL] getopt unexpected option %d\n", c);
            return -1;
        }
    }
    if (seen_a != 1 || seen_b != 1 || !fval || strcmp(fval, "val") != 0 ||
        !oval || strcmp(oval, "out.txt") != 0 || optind != 6 ||
        strcmp(av[optind], "-x") != 0) {
        printf("[FAIL] getopt parsed state mismatch (optind=%d)\n", optind);
        return -1;
    }

    char *av_err[] = {"prog", "-z", "-f", NULL};
    optind = 1;
    int c1 = getopt(3, av_err, ":f:");
    int o1 = optopt;
    int c2 = getopt(3, av_err, ":f:");
    int o2 = optopt;
    if (c1 != '?' || o1 != 'z' || c2 != ':' || o2 != 'f') {
        printf("[FAIL] getopt error handling mismatch (%d/%c, %d/%c)\n", c1, o1,
               c2, o2);
        return -1;
    }

    printf("[OK] atexit LIFO, qsort/bsearch, strtol/strtoul, and getopt "
           "verified\n");
    return 0;
}

static int test_alarm_rename_realpath(void) {
    /* 1. alarm() cancel + SIGALRM delivery. */
    struct sigaction sa = {0};
    sa.sa_handler = alrm_handler;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGALRM, &sa, NULL) != 0) {
        printf("[FAIL] sigaction(SIGALRM) failed\n");
        return -1;
    }
    if (alarm(10u) != 0u) {
        printf("[FAIL] initial alarm(10) expected 0\n");
        return -1;
    }
    unsigned int rem = alarm(0u);
    if (rem == 0u || rem > 10u) {
        printf("[FAIL] alarm(0) expected remaining 1..10 got %u\n", rem);
        return -1;
    }
    g_alrm_hits = 0;
    (void)alarm(1u);
    struct timespec wait_ts = {.tv_sec = 1, .tv_nsec = 500000000L};
    (void)clock_nanosleep(CLOCK_MONOTONIC, 0, &wait_ts, NULL);
    if (g_alrm_hits != 1) {
        printf("[FAIL] alarm(1) expected 1 SIGALRM got %d\n", (int)g_alrm_hits);
        return -1;
    }

    /* 2. rename, renameat, and realpath. */
    if (mkdir("/tmp/ut_d1", 0755) != 0 || mkdir("/tmp/ut_d2", 0755) != 0) {
        printf("[FAIL] mkdir /tmp/ut_d* failed\n");
        return -1;
    }
    int fd =
        open("/tmp/ut_d1/a.txt", O_CREAT | O_RDWR | O_TRUNC | O_CLOEXEC, 0644);
    if (fd < 0 || write(fd, "hello", 5u) != 5) {
        printf("[FAIL] create /tmp/ut_d1/a.txt failed\n");
        if (fd >= 0) {
            close(fd);
        }
        return -1;
    }
    close(fd);

    int fd2 =
        open("/tmp/ut_d2/b.txt", O_CREAT | O_RDWR | O_TRUNC | O_CLOEXEC, 0644);
    if (fd2 < 0 || write(fd2, "old", 3u) != 3) {
        if (fd2 >= 0) {
            close(fd2);
        }
        return -1;
    }
    close(fd2);

    /* Cross-directory rename overwriting existing target file. */
    if (rename("/tmp/ut_d1/a.txt", "/tmp/ut_d2/b.txt") != 0) {
        printf("[FAIL] rename cross-dir overwrite failed errno=%d\n", errno);
        return -1;
    }
    struct stat st = {0};
    if (stat("/tmp/ut_d1/a.txt", &st) == 0 ||
        stat("/tmp/ut_d2/b.txt", &st) != 0 || st.st_size != 5) {
        printf("[FAIL] rename result stat mismatch\n");
        return -1;
    }

    /* renameat with open directory FDs + EROFS / ENOTEMPTY checks. */
    int dfd2 = open("/tmp/ut_d2", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    int dfd1 = open("/tmp/ut_d1", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (dfd1 < 0 || dfd2 < 0) {
        if (dfd1 >= 0) {
            close(dfd1);
        }
        if (dfd2 >= 0) {
            close(dfd2);
        }
        return -1;
    }
    if (renameat(dfd2, "b.txt", dfd1, "c.txt") != 0) {
        printf("[FAIL] renameat failed errno=%d\n", errno);
        close(dfd1);
        close(dfd2);
        return -1;
    }
    close(dfd1);
    close(dfd2);

    errno = 0;
    if (rename("/boot/sh", "/tmp/sh_moved") != -1 || errno != EROFS) {
        printf("[FAIL] rename(/boot/sh) expected EROFS got %d\n", errno);
        return -1;
    }
    errno = 0;
    if (rename("/tmp/ut_d2", "/tmp/ut_d1") != -1 || errno != ENOTEMPTY) {
        printf("[FAIL] rename over non-empty dir expected ENOTEMPTY got %d\n",
               errno);
        return -1;
    }

    /* realpath with caller buffer and NULL malloc buffer. */
    char resolved[PATH_MAX];
    char *rp1 = realpath("/tmp/ut_d2/../ut_d1/./c.txt", resolved);
    char *rp2 = realpath("/tmp/ut_d1/c.txt", NULL);
    if (!rp1 || rp1 != resolved || strcmp(rp1, "/tmp/ut_d1/c.txt") != 0 ||
        !rp2 || strcmp(rp2, "/tmp/ut_d1/c.txt") != 0) {
        printf("[FAIL] realpath mismatch ('%s' / '%s')\n", rp1 ? rp1 : "(null)",
               rp2 ? rp2 : "(null)");
        free(rp2);
        return -1;
    }
    free(rp2);

    errno = 0;
    if (realpath("/tmp/no_such_path", resolved) != NULL || errno != ENOENT) {
        printf("[FAIL] realpath missing expected ENOENT got %d\n", errno);
        return -1;
    }

    (void)unlink("/tmp/ut_d1/c.txt");
    (void)rmdir("/tmp/ut_d1");
    (void)rmdir("/tmp/ut_d2");

    printf("[OK] alarm SIGALRM, rename/renameat, and realpath verified\n");
    return 0;
}

static int test_sysconf_tty_and_proclist(void) {
    /* 1. sysconf() Base values, indeterminate preservation, and EINVAL. */
    if (sysconf(_SC_PAGESIZE) != 4096L || sysconf(_SC_CLK_TCK) != 1000L ||
        sysconf(_SC_OPEN_MAX) != OPEN_MAX || sysconf(_SC_VERSION) != 202405L ||
        sysconf(_SC_2_VERSION) != 202405L || sysconf(_SC_THREADS) != 202405L ||
        sysconf(_SC_SHARED_MEMORY_OBJECTS) != 202405L) {
        printf("[FAIL] sysconf Base values mismatch\n");
        return -1;
    }
    errno = EAGAIN;
    if (sysconf(_SC_SPAWN) != -1L || errno != EAGAIN) {
        printf("[FAIL] sysconf(_SC_SPAWN) altered errno (%d)\n", errno);
        return -1;
    }
    errno = 0;
    if (sysconf(-999) != -1L || errno != EINVAL) {
        printf("[FAIL] sysconf(-999) expected EINVAL got %d\n", errno);
        return -1;
    }

    /* 2. confstr() _CS_PATH, truncation, and EINVAL. */
    char cbuf[32];
    size_t clen = confstr(_CS_PATH, cbuf, sizeof(cbuf));
    if (clen != 6u || strcmp(cbuf, "/boot") != 0) {
        printf("[FAIL] confstr(_CS_PATH) got len=%zu '%s'\n", clen, cbuf);
        return -1;
    }
    char small[4];
    if (confstr(_CS_PATH, small, sizeof(small)) != 6u ||
        strcmp(small, "/bo") != 0) {
        printf("[FAIL] confstr truncation failed\n");
        return -1;
    }
    errno = 0;
    if (confstr(-1, cbuf, sizeof(cbuf)) != 0u || errno != EINVAL) {
        printf("[FAIL] confstr(-1) expected EINVAL got %d\n", errno);
        return -1;
    }

    /* 3. pathconf() and fpathconf(). */
    if (pathconf("/", _PC_PATH_MAX) != PATH_MAX ||
        pathconf("/boot", _PC_NAME_MAX) != NAME_MAX) {
        printf("[FAIL] pathconf values mismatch\n");
        return -1;
    }
    errno = 0;
    if (pathconf("/no_such_pc_file", _PC_PATH_MAX) != -1L || errno != ENOENT) {
        printf("[FAIL] pathconf missing expected ENOENT got %d\n", errno);
        return -1;
    }
    errno = 0;
    if (fpathconf(-1, _PC_PATH_MAX) != -1L || errno != EBADF) {
        printf("[FAIL] fpathconf(-1) expected EBADF got %d\n", errno);
        return -1;
    }
    int pfd[2] = {-1, -1};
    if (pipe2(pfd, O_CLOEXEC) != 0) {
        printf("[FAIL] pipe2 for fpathconf/ttyname failed\n");
        return -1;
    }
    if (fpathconf(pfd[0], _PC_PIPE_BUF) != PIPE_BUF) {
        printf("[FAIL] fpathconf(_PC_PIPE_BUF) mismatch\n");
        close(pfd[0]);
        close(pfd[1]);
        return -1;
    }

    /* 4. gethostname(), ctermid(), ttyname(), ttyname_r(). */
    char hbuf[64];
    if (gethostname(hbuf, sizeof(hbuf)) != 0 ||
        strcmp(hbuf, "microkernel") != 0) {
        printf("[FAIL] gethostname mismatch '%s'\n", hbuf);
        close(pfd[0]);
        close(pfd[1]);
        return -1;
    }
    char ctbuf[L_ctermid];
    if (strcmp(ctermid(NULL), "/dev/tty") != 0 ||
        strcmp(ctermid(ctbuf), "/dev/tty") != 0) {
        printf("[FAIL] ctermid mismatch\n");
        close(pfd[0]);
        close(pfd[1]);
        return -1;
    }
    char tbuf[32];
    if (ttyname_r(pfd[0], tbuf, sizeof(tbuf)) != ENOTTY ||
        ttyname_r(STDIN_FILENO, tbuf, 4u) != ERANGE ||
        ttyname_r(STDIN_FILENO, tbuf, sizeof(tbuf)) != 0 ||
        strcmp(tbuf, "/dev/tty") != 0) {
        printf("[FAIL] ttyname_r checks failed\n");
        close(pfd[0]);
        close(pfd[1]);
        return -1;
    }
    close(pfd[0]);
    close(pfd[1]);
    char *tn = ttyname(STDIN_FILENO);
    if (!tn || strcmp(tn, "/dev/tty") != 0) {
        printf("[FAIL] ttyname(STDIN_FILENO) mismatch\n");
        return -1;
    }

    /* 5. tcgetsid(), tcgetwinsize(), tcsetwinsize() round-trip. */
    if (tcgetsid(STDIN_FILENO) <= 0) {
        printf("[FAIL] tcgetsid failed\n");
        return -1;
    }
    struct winsize orig_ws = {0};
    struct winsize set_ws = {.ws_row = 40u, .ws_col = 120u};
    struct winsize got_ws = {0};
    if (tcgetwinsize(STDIN_FILENO, &orig_ws) != 0 || orig_ws.ws_row == 0u ||
        orig_ws.ws_col == 0u || tcsetwinsize(STDIN_FILENO, &set_ws) != 0 ||
        tcgetwinsize(STDIN_FILENO, &got_ws) != 0 || got_ws.ws_row != 40u ||
        got_ws.ws_col != 120u) {
        printf("[FAIL] tcgetwinsize/tcsetwinsize round-trip failed\n");
        return -1;
    }
    (void)tcsetwinsize(STDIN_FILENO, &orig_ws);

    /* 6. ProcList() kernel snapshot check. */
    struct __k_proc_info plist[PROC_LIST_MAX];
    memset(plist, 0, sizeof(plist));
    long nproc = ProcList(plist, PROC_LIST_MAX);
    int seen_sysproc = 0;
    int seen_self = 0;
    pid_t me = getpid();
    for (long i = 0; i < nproc; i++) {
        if (plist[i].pid == 1u && strcmp(plist[i].comm, "sysproc") == 0) {
            seen_sysproc = 1;
        }
        if ((pid_t)plist[i].pid == me &&
            strcmp(plist[i].comm, "utilstest") == 0) {
            seen_self = 1;
        }
    }
    if (nproc < 3 || !seen_sysproc || !seen_self) {
        printf("[FAIL] ProcList n=%ld sysproc=%d self=%d\n", nproc,
               seen_sysproc, seen_self);
        return -1;
    }

    printf("[OK] sysconf, confstr, pathconf, gethostname, ttyname, "
           "tcgetwinsize, and ProcList verified\n");
    return 0;
}

static int test_cred_pwd_grp_rlimit(void) {
    /* 1. Initial root credentials, groups, and getlogin/getlogin_r. */
    gid_t grps[8] = {99u};
    int ng = getgroups(8, grps);
    if (getuid() != 0u || geteuid() != 0u || getgid() != 0u ||
        getegid() != 0u || ng != 1 || grps[0] != 0u ||
        getgroups(0, NULL) != 1) {
        printf("[FAIL] initial credentials mismatch\n");
        return -1;
    }
    char lbuf[32];
    if (strcmp(getlogin(), "root") != 0 || getlogin_r(lbuf, 2u) != ERANGE ||
        getlogin_r(lbuf, sizeof(lbuf)) != 0 || strcmp(lbuf, "root") != 0) {
        printf("[FAIL] getlogin/getlogin_r failed\n");
        return -1;
    }

    /* 2. <pwd.h> and <grp.h> lookups and reentrant _r variants. */
    struct passwd *pw = getpwuid(0u);
    struct passwd *pwn = getpwnam("nobody");
    if (!pw || strcmp(pw->pw_name, "root") != 0 || pw->pw_uid != 0u || !pwn ||
        pwn->pw_uid != 65534u || getpwuid(12345u) != NULL) {
        printf("[FAIL] getpwuid/getpwnam failed\n");
        return -1;
    }
    struct passwd pwr;
    struct passwd *pw_res = NULL;
    char pbuf[128];
    if (getpwuid_r(0u, &pwr, pbuf, 4u, &pw_res) != ERANGE ||
        getpwuid_r(0u, &pwr, pbuf, sizeof(pbuf), &pw_res) != 0 ||
        pw_res != &pwr || strcmp(pwr.pw_name, "root") != 0 ||
        getpwnam_r("no_such_user", &pwr, pbuf, sizeof(pbuf), &pw_res) != 0 ||
        pw_res != NULL) {
        printf("[FAIL] getpwuid_r/getpwnam_r failed\n");
        return -1;
    }

    struct group *gr = getgrgid(0u);
    struct group *grw = getgrnam("wheel");
    if (!gr || strcmp(gr->gr_name, "root") != 0 || !grw || grw->gr_gid != 10u ||
        getgrgid(12345u) != NULL) {
        printf("[FAIL] getgrgid/getgrnam failed\n");
        return -1;
    }
    struct group grr;
    struct group *gr_res = NULL;
    char gbuf[128];
    if (getgrgid_r(0u, &grr, gbuf, 4u, &gr_res) != ERANGE ||
        getgrgid_r(0u, &grr, gbuf, sizeof(gbuf), &gr_res) != 0 ||
        gr_res != &grr || !grr.gr_mem || !grr.gr_mem[0] ||
        strcmp(grr.gr_mem[0], "root") != 0) {
        printf("[FAIL] getgrgid_r failed\n");
        return -1;
    }

    /* 3. Fork child to test RLIMIT_NOFILE, credential drop, EPERM, and nice. */
    pid_t child = fork();
    if (child < 0) {
        printf("[FAIL] cred fork failed\n");
        return -1;
    }
    if (child == 0) {
        struct rlimit rl = {0, 0};
        if (getrlimit(RLIMIT_NOFILE, &rl) != 0 || rl.rlim_cur != OPEN_MAX) {
            _exit(10);
        }
        struct rlimit bad = {20UL, 10UL};
        errno = 0;
        if (setrlimit(RLIMIT_NOFILE, &bad) != -1 || errno != EINVAL) {
            _exit(11);
        }
        struct rlimit tight = {5UL, 5UL};
        if (setrlimit(RLIMIT_NOFILE, &tight) != 0) {
            _exit(12);
        }
        int p1[2] = {-1, -1};
        int p2[2] = {-1, -1};
        if (pipe2(p1, O_CLOEXEC) != 0) {
            _exit(13);
        }
        errno = 0;
        if (pipe2(p2, O_CLOEXEC) != -1 || errno != EMFILE) {
            _exit(14);
        }
        close(p1[0]);
        close(p1[1]);

        /* seteuid drop + restore via saved UID, then permanent setuid drop. */
        if (seteuid(65534u) != 0 || geteuid() != 65534u || getuid() != 0u) {
            _exit(15);
        }
        if (seteuid(0u) != 0 || geteuid() != 0u) {
            _exit(16);
        }
        if (setgid(65534u) != 0 || getgid() != 65534u || getegid() != 65534u) {
            _exit(17);
        }
        if (setuid(65534u) != 0 || getuid() != 65534u || geteuid() != 65534u) {
            _exit(18);
        }
        errno = 0;
        if (setuid(0u) != -1 || errno != EPERM) {
            _exit(19);
        }
        struct rlimit raise = {5UL, 10UL};
        errno = 0;
        if (setrlimit(RLIMIT_NOFILE, &raise) != -1 || errno != EPERM) {
            _exit(20);
        }
        if (ProcSetNice(0, 5, 1) != 25L || ProcGetNice(0) != 25L) {
            _exit(21);
        }
        if (ProcSetNice(0, -1, 1) != -EPERM) {
            _exit(22);
        }
        _exit(0);
    }

    int st = 0;
    if (waitpid(child, &st, 0) != child || !WIFEXITED(st) ||
        WEXITSTATUS(st) != 0) {
        printf("[FAIL] cred/rlimit child exited status=%d\n",
               WIFEXITED(st) ? WEXITSTATUS(st) : -1);
        return -1;
    }

    printf("[OK] credentials, pwd/grp, getlogin, rlimit, and nice verified\n");
    return 0;
}

static int test_signal_sched_process_utils(void) {
    int pmax = sched_get_priority_max(SCHED_FIFO);
    int pmin = sched_get_priority_min(SCHED_FIFO);
    if (pmax <= pmin || sched_get_priority_max(SCHED_OTHER) != 0 ||
        sched_get_priority_max(-1) != -1 || errno != EINVAL) {
        printf("[FAIL] sched priority range max=%d min=%d\n", pmax, pmin);
        return -1;
    }
    struct timespec rr = {0, 0};
    if (sched_rr_get_interval(0, &rr) != 0 || rr.tv_nsec <= 0) {
        printf("[FAIL] sched_rr_get_interval %ld.%09ld\n", (long)rr.tv_sec,
               rr.tv_nsec);
        return -1;
    }
    printf("[OK] sched priority range and round-robin interval verified\n");

    struct timespec s0 = {0, 0};
    struct timespec s1 = {0, 0};
    (void)clock_gettime(CLOCK_MONOTONIC, &s0);
    pid_t sp = fork();
    if (sp == 0) {
        char *const sargv[] = {"sleep", "--", "1", NULL};
        (void)execv("/bin/sleep", sargv);
        _exit(127);
    }
    int sst = 0;
    if (waitpid(sp, &sst, 0) != sp || WEXITSTATUS(sst) != 0) {
        printf("[FAIL] sleep utility st=0x%x\n", sst);
        return -1;
    }
    (void)clock_gettime(CLOCK_MONOTONIC, &s1);
    long elapsed_ms =
        (s1.tv_sec - s0.tv_sec) * 1000L + (s1.tv_nsec - s0.tv_nsec) / 1000000L;
    if (elapsed_ms < 900L || elapsed_ms > 5000L) {
        printf("[FAIL] sleep 1 elapsed %ld ms\n", elapsed_ms);
        return -1;
    }
    printf("[OK] sleep utility suspended for about one second\n");

    int out_p[2] = {-1, -1};
    int err_p[2] = {-1, -1};
    if (pipe(out_p) != 0 || pipe(err_p) != 0) {
        printf("[FAIL] time pipes\n");
        return -1;
    }
    pid_t tp = fork();
    if (tp == 0) {
        (void)dup2(out_p[1], STDOUT_FILENO);
        (void)dup2(err_p[1], STDERR_FILENO);
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        char *const targv[] = {"time", "-p", "true", NULL};
        (void)execv("/bin/time", targv);
        _exit(127);
    }
    (void)close(out_p[1]);
    (void)close(err_p[1]);
    char tout[64] = {0};
    char terr[128] = {0};
    ssize_t tn_out = read(out_p[0], tout, sizeof(tout) - 1u);
    ssize_t tn_err = read(err_p[0], terr, sizeof(terr) - 1u);
    (void)close(out_p[0]);
    (void)close(err_p[0]);
    int tst = 0;
    if (waitpid(tp, &tst, 0) != tp || WEXITSTATUS(tst) != 0 || tn_out != 0 ||
        tn_err <= 0 || !strstr(terr, "real ") || !strstr(terr, "user ") ||
        !strstr(terr, "sys ")) {
        printf("[FAIL] time utility st=0x%x out=%ld err='%s'\n", tst,
               (long)tn_out, terr);
        return -1;
    }
    printf("[OK] time utility reported real/user/sys on stderr\n");

    pid_t o1 = fork();
    if (o1 == 0) {
        char *const oargv[] = {"timeout", "5", "true", NULL};
        (void)execv("/bin/timeout", oargv);
        _exit(127);
    }
    int ost = 0;
    if (waitpid(o1, &ost, 0) != o1 || WEXITSTATUS(ost) != 0) {
        printf("[FAIL] timeout passing command st=0x%x\n", ost);
        return -1;
    }
    (void)clock_gettime(CLOCK_MONOTONIC, &s0);
    pid_t o2 = fork();
    if (o2 == 0) {
        char *const oargv[] = {"timeout", "0.2", "sleep", "30", NULL};
        (void)execv("/bin/timeout", oargv);
        _exit(127);
    }
    if (waitpid(o2, &ost, 0) != o2 || WEXITSTATUS(ost) != 124) {
        printf("[FAIL] timeout expiry st=0x%x\n", ost);
        return -1;
    }
    (void)clock_gettime(CLOCK_MONOTONIC, &s1);
    elapsed_ms =
        (s1.tv_sec - s0.tv_sec) * 1000L + (s1.tv_nsec - s0.tv_nsec) / 1000000L;
    if (elapsed_ms > 5000L) {
        printf("[FAIL] timeout took %ld ms to terminate the child\n",
               elapsed_ms);
        return -1;
    }
    pid_t o3 = fork();
    if (o3 == 0) {
        char *const oargv[] = {"timeout", "-s",    "KILL", "-p", "--",
                               "0.15",    "sleep", "30",   NULL};
        (void)execv("/bin/timeout", oargv);
        _exit(127);
    }
    if (waitpid(o3, &ost, 0) != o3 || WEXITSTATUS(ost) != 128 + SIGKILL) {
        printf("[FAIL] timeout -s KILL -p st=0x%x\n", ost);
        return -1;
    }
    printf("[OK] timeout utility enforced limits and -s/-p/-- options\n");

    if (chdir("/tmp") != 0) {
        printf("[FAIL] chdir /tmp for nohup errno=%d\n", errno);
        return -1;
    }
    (void)unlink("nohup.out");
    pid_t np = fork();
    if (np == 0) {
        char *const nargv[] = {"nohup", "--", "true", NULL};
        (void)execv("/bin/nohup", nargv);
        _exit(127);
    }
    int nst = 0;
    if (waitpid(np, &nst, 0) != np || WEXITSTATUS(nst) != 0) {
        printf("[FAIL] nohup st=0x%x\n", nst);
        return -1;
    }
    (void)unlink("nohup.out");
    printf("[OK] nohup utility ran a command immune to SIGHUP\n");
    return 0;
}

static int test_vfs_links_fifo_statvfs_temp(void) {
    /* 1. chmod/fchmod/chown/lchown/faccessat. */
    int fd = open("/tmp/v33_f", O_RDWR | O_CREAT | O_TRUNC | O_CLOEXEC, 0644u);
    if (fd < 0) {
        printf("[FAIL] v33 create file failed\n");
        return -1;
    }
    if (pwrite(fd, "0123456789", 10u, 0) != 10 ||
        pwrite(fd, "ABC", 3u, 4) != 3) {
        printf("[FAIL] pwrite failed\n");
        close(fd);
        return -1;
    }
    char pbuf[16] = {0};
    if (pread(fd, pbuf, 10u, 0) != 10 || strcmp(pbuf, "0123ABC789") != 0 ||
        lseek(fd, 0, SEEK_CUR) != 0) {
        printf("[FAIL] pread or offset preservation failed ('%s')\n", pbuf);
        close(fd);
        return -1;
    }
    if (fchmod(fd, 0750u) != 0 || fchown(fd, 1000u, 2000u) != 0) {
        printf("[FAIL] fchmod/fchown failed\n");
        close(fd);
        return -1;
    }
    struct stat st = {0};
    if (fstat(fd, &st) != 0 || (st.st_mode & 0777u) != 0750u ||
        st.st_uid != 1000u || st.st_gid != 2000u) {
        printf("[FAIL] fstat mode/uid/gid mismatch\n");
        close(fd);
        return -1;
    }
    if (posix_close(fd, POSIX_CLOSE_RESTART) != 0) {
        printf("[FAIL] posix_close failed\n");
        return -1;
    }
    if (truncate("/tmp/v33_f", 5) != 0 || stat("/tmp/v33_f", &st) != 0 ||
        st.st_size != 5 ||
        faccessat(AT_FDCWD, "/tmp/v33_f", R_OK | X_OK, 0) != 0) {
        printf("[FAIL] truncate or faccessat failed\n");
        return -1;
    }

    /* 2. Hard links and symbolic links (including ELOOP). */
    if (link("/tmp/v33_f", "/tmp/v33_hl") != 0 ||
        stat("/tmp/v33_hl", &st) != 0 || st.st_nlink != 2u) {
        printf("[FAIL] hard link failed (nlink=%u)\n", (unsigned)st.st_nlink);
        return -1;
    }
    if (symlink("/tmp/v33_f", "/tmp/v33_sl") != 0) {
        printf("[FAIL] symlink failed\n");
        return -1;
    }
    char lbuf[64] = {0};
    ssize_t ln = readlink("/tmp/v33_sl", lbuf, sizeof(lbuf) - 1u);
    struct stat lst = {0};
    if (ln != 10 || strcmp(lbuf, "/tmp/v33_f") != 0 ||
        lstat("/tmp/v33_sl", &lst) != 0 || !S_ISLNK(lst.st_mode) ||
        stat("/tmp/v33_sl", &st) != 0 || !S_ISREG(st.st_mode) ||
        st.st_size != 5) {
        printf("[FAIL] readlink/lstat/stat symlink follow failed\n");
        return -1;
    }
    (void)symlink("/tmp/v33_loop2", "/tmp/v33_loop1");
    (void)symlink("/tmp/v33_loop1", "/tmp/v33_loop2");
    errno = 0;
    if (stat("/tmp/v33_loop1", &st) != -1 || errno != ELOOP) {
        printf("[FAIL] symlink ELOOP check failed errno=%d\n", errno);
        return -1;
    }
    (void)unlink("/tmp/v33_loop1");
    (void)unlink("/tmp/v33_loop2");
    (void)unlink("/tmp/v33_sl");
    (void)unlink("/tmp/v33_f");
    /* Hard link must survive unlink of original path. */
    if (stat("/tmp/v33_hl", &st) != 0 || st.st_nlink != 1u || st.st_size != 5) {
        printf("[FAIL] hard link did not survive unlink\n");
        return -1;
    }
    if (remove("/tmp/v33_hl") != 0) {
        printf("[FAIL] remove() file failed\n");
        return -1;
    }

    /* 3. FIFO mkfifo + cross-process blocking open/write/read. */
    if (mkfifo("/tmp/v33_fifo", 0660u) != 0 ||
        stat("/tmp/v33_fifo", &st) != 0 || !S_ISFIFO(st.st_mode)) {
        printf("[FAIL] mkfifo failed\n");
        return -1;
    }
    pid_t pid = fork();
    if (pid < 0) {
        (void)unlink("/tmp/v33_fifo");
        return -1;
    }
    if (pid == 0) {
        int wf = open("/tmp/v33_fifo", O_WRONLY | O_CLOEXEC);
        if (wf < 0) {
            _exit(1);
        }
        (void)write(wf, "fifo_ok", 7u);
        (void)close(wf);
        _exit(0);
    }
    int rf = open("/tmp/v33_fifo", O_RDONLY | O_CLOEXEC);
    char fbuf[16] = {0};
    ssize_t fn = (rf >= 0) ? read(rf, fbuf, sizeof(fbuf) - 1u) : -1;
    if (rf >= 0) {
        (void)close(rf);
    }
    int wst = 0;
    (void)waitpid(pid, &wst, 0);
    (void)unlink("/tmp/v33_fifo");
    if (fn != 7 || strcmp(fbuf, "fifo_ok") != 0) {
        printf("[FAIL] FIFO read failed fn=%ld '%s'\n", (long)fn, fbuf);
        return -1;
    }

    /* 4. posix_getdents, scandir/alphasort, readdir_r, statvfs/fstatvfs. */
    int dfd = open("/boot", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (dfd < 0) {
        return -1;
    }
    uint8_t dbuf[1024];
    int saw_sh = 0;
    for (;;) {
        ssize_t got = posix_getdents(dfd, dbuf, sizeof(dbuf), 0);
        if (got <= 0) {
            break;
        }
        size_t off = 0u;
        while (off < (size_t)got) {
            struct posix_dent *pd = (struct posix_dent *)(dbuf + off);
            if (strcmp(pd->d_name, "sh") == 0 && pd->d_type == DT_REG) {
                saw_sh = 1;
            }
            off += pd->d_reclen;
        }
    }
    struct statvfs sv = {0};
    struct statvfs fsv = {0};
    int sf_ok = (statvfs("/tmp", &sv) == 0 && fstatvfs(dfd, &fsv) == 0 &&
                 sv.f_bsize == 4096UL && (fsv.f_flag & ST_RDONLY) != 0UL);
    (void)close(dfd);
    struct dirent **slist = NULL;
    int sc = scandir("/boot", &slist, NULL, alphasort);
    int sorted = (sc >= 3);
    for (int i = 1; i < sc; i++) {
        if (strcmp(slist[i - 1]->d_name, slist[i]->d_name) > 0) {
            sorted = 0;
        }
    }
    for (int i = 0; i < sc; i++) {
        free(slist[i]);
    }
    free(slist);
    DIR *dirp = opendir("/boot");
    struct dirent rent;
    struct dirent *rres = NULL;
    int rr_ok = (dirp && readdir_r(dirp, &rent, &rres) == 0 && rres == &rent);
    if (dirp) {
        (void)closedir(dirp);
    }
    if (!saw_sh || !sf_ok || !sorted || !rr_ok) {
        printf("[FAIL] getdents=%d statvfs=%d scandir=%d readdir_r=%d\n",
               saw_sh, sf_ok, sorted, rr_ok);
        return -1;
    }

    /* 5. mkstemp, mkostemp, mkdtemp, tmpfile, tmpnam. */
    char t1[] = "/tmp/ut_mkXXXXXX";
    int tfd = mkstemp(t1);
    char t2[] = "/tmp/ut_mdXXXXXX";
    char *td = mkdtemp(t2);
    FILE *tfp = tmpfile();
    char tn[L_tmpnam];
    char *tnp = tmpnam(tn);
    if (tfd < 0 || !td || !tfp || !tnp) {
        printf("[FAIL] temp file helpers failed\n");
        if (tfd >= 0) {
            close(tfd);
        }
        if (tfp) {
            fclose(tfp);
        }
        return -1;
    }
    (void)close(tfd);
    (void)unlink(t1);
    (void)remove(t2);
    (void)fputs("tmp", tfp);
    rewind(tfp);
    char rtmp[8] = {0};
    (void)fgets(rtmp, sizeof(rtmp), tfp);
    (void)fclose(tfp);
    if (strcmp(rtmp, "tmp") != 0) {
        printf("[FAIL] tmpfile round-trip failed\n");
        return -1;
    }

    printf("[OK] VFS chmod/chown, links, FIFO, pread/pwrite, getdents, "
           "statvfs, and temp files verified\n");
    return 0;
}

static int test_regex_glob_wordexp_tar_cpio(void) {
    /* 1. <tar.h> and <cpio.h> format constants. */
    if (strcmp(TMAGIC, "ustar") != 0 || TMAGLEN != 6 ||
        strcmp(TVERSION, "00") != 0 || REGTYPE != '0' || DIRTYPE != '5' ||
        TUREAD != 00400 || strcmp(MAGIC, "070707") != 0 || C_ISREG != 0100000 ||
        C_ISDIR != 0040000) {
        printf("[FAIL] tar.h/cpio.h constants mismatch\n");
        return -1;
    }

    /* 2. <regex.h> ERE alternation, leftmost-longest, groups, ICASE, NEWLINE.
     */
    regex_t re;
    regmatch_t pm[4];
    if (regcomp(&re, "([[:alpha:]]+)=([0-9]{2,4})", REG_EXTENDED) != 0 ||
        re.re_nsub != 2u || regexec(&re, "xx foo=12345 yy", 3u, pm, 0) != 0 ||
        pm[0].rm_so != 3 || pm[0].rm_eo != 11 || pm[1].rm_so != 3 ||
        pm[1].rm_eo != 6 || pm[2].rm_so != 7 || pm[2].rm_eo != 11) {
        printf("[FAIL] regex ERE group/bound match failed\n");
        regfree(&re);
        return -1;
    }
    regfree(&re);

    /* Leftmost-longest alternation: (a|ab) on "ab" must match "ab". */
    if (regcomp(&re, "a|ab", REG_EXTENDED) != 0 ||
        regexec(&re, "ab", 1u, pm, 0) != 0 || pm[0].rm_so != 0 ||
        pm[0].rm_eo != 2) {
        printf("[FAIL] regex leftmost-longest alternation failed\n");
        regfree(&re);
        return -1;
    }
    regfree(&re);

    /* BRE backreference \([a-z]*\)=\1, REG_ICASE, REG_NEWLINE, regerror. */
    if (regcomp(&re, "^\\([a-z]\\{2,\\}\\)=\\1$", REG_ICASE | REG_NEWLINE) !=
            0 ||
        regexec(&re, "line1\nFoo=fOO\nline3", 2u, pm, 0) != 0 ||
        pm[0].rm_so != 6 || pm[0].rm_eo != 13 ||
        regexec(&re, "foo=bar", 0u, NULL, 0) != REG_NOMATCH) {
        printf("[FAIL] regex BRE backref/ICASE/NEWLINE failed\n");
        regfree(&re);
        return -1;
    }
    regfree(&re);

    int bad_rc = regcomp(&re, "[unclosed", REG_EXTENDED);
    char ebuf[64] = {0};
    if (bad_rc != REG_EBRACK ||
        regerror(bad_rc, &re, ebuf, sizeof(ebuf)) < 2u || ebuf[0] == '\0') {
        printf("[FAIL] regex regerror/REG_EBRACK failed rc=%d\n", bad_rc);
        return -1;
    }

    /* 3. <glob.h>: wildcard expansion, sorting, GLOB_MARK, GLOB_DOOFFS/APPEND.
     */
    (void)mkdir("/tmp/gdir", 0755u);
    (void)mkdir("/tmp/gdir/sub", 0755u);
    int fd1 = open("/tmp/gdir/b.txt", O_CREAT | O_WRONLY | O_CLOEXEC, 0644u);
    int fd2 = open("/tmp/gdir/a.txt", O_CREAT | O_WRONLY | O_CLOEXEC, 0644u);
    int fd3 = open("/tmp/gdir/.hid", O_CREAT | O_WRONLY | O_CLOEXEC, 0644u);
    if (fd1 >= 0) {
        (void)close(fd1);
    }
    if (fd2 >= 0) {
        (void)close(fd2);
    }
    if (fd3 >= 0) {
        (void)close(fd3);
    }

    glob_t g = {0};
    g.gl_offs = 1u;
    if (glob("/tmp/gdir/*.txt", GLOB_DOOFFS, NULL, &g) != 0 ||
        g.gl_pathc != 2u || g.gl_pathv[0] != NULL ||
        strcmp(g.gl_pathv[1], "/tmp/gdir/a.txt") != 0 ||
        strcmp(g.gl_pathv[2], "/tmp/gdir/b.txt") != 0) {
        printf("[FAIL] glob *.txt sorted/DOOFFS failed count=%zu\n",
               g.gl_pathc);
        globfree(&g);
        return -1;
    }
    if (glob("/tmp/gdir/s*", GLOB_DOOFFS | GLOB_APPEND | GLOB_MARK, NULL, &g) !=
            0 ||
        g.gl_pathc != 3u || strcmp(g.gl_pathv[3], "/tmp/gdir/sub/") != 0) {
        printf("[FAIL] glob APPEND/MARK failed count=%zu\n", g.gl_pathc);
        globfree(&g);
        return -1;
    }
    globfree(&g);

    if (glob("/tmp/gdir/nope*", 0, NULL, &g) != GLOB_NOMATCH ||
        glob("/tmp/gdir/nope*", GLOB_NOCHECK, NULL, &g) != 0 ||
        g.gl_pathc != 1u || strcmp(g.gl_pathv[0], "/tmp/gdir/nope*") != 0) {
        printf("[FAIL] glob NOMATCH/NOCHECK failed\n");
        globfree(&g);
        return -1;
    }
    globfree(&g);

    /* 4. <wordexp.h>: quotes, $VAR, ${VAR:-def}, $((arith)), glob, cmdsub. */
    (void)setenv("WE_NAME", "micro", 1);
    (void)unsetenv("WE_MISS");
    wordexp_t we = {0};
    if (wordexp("'$WE_NAME' \"${WE_NAME}:${WE_MISS:-ok}\" $((6*7)) "
                "/tmp/gdir/*.txt $(echo hi)",
                &we, 0) != 0 ||
        we.we_wordc != 6u || strcmp(we.we_wordv[0], "$WE_NAME") != 0 ||
        strcmp(we.we_wordv[1], "micro:ok") != 0 ||
        strcmp(we.we_wordv[2], "42") != 0 ||
        strcmp(we.we_wordv[3], "/tmp/gdir/a.txt") != 0 ||
        strcmp(we.we_wordv[4], "/tmp/gdir/b.txt") != 0 ||
        strcmp(we.we_wordv[5], "hi") != 0) {
        printf("[FAIL] wordexp expansion failed count=%zu\n", we.we_wordc);
        wordfree(&we);
        return -1;
    }
    if (wordexp("$(echo blocked)", &we, WRDE_REUSE | WRDE_NOCMD) !=
            WRDE_CMDSUB ||
        wordexp("$WE_MISS", &we, WRDE_UNDEF) != WRDE_BADVAL ||
        wordexp("a | b", &we, 0) != WRDE_BADCHAR) {
        printf("[FAIL] wordexp error flags failed\n");
        wordfree(&we);
        return -1;
    }
    wordfree(&we);
    (void)unsetenv("WE_NAME");
    (void)unlink("/tmp/gdir/a.txt");
    (void)unlink("/tmp/gdir/b.txt");
    (void)unlink("/tmp/gdir/.hid");
    (void)rmdir("/tmp/gdir/sub");
    (void)rmdir("/tmp/gdir");

    printf("[OK] <regex.h>, <glob.h>, <wordexp.h>, <tar.h>, and <cpio.h> "
           "verified\n");
    return 0;
}

static int run_cmd_capture(const char *cmd, char *buf, size_t sz) {
    FILE *fp = popen(cmd, "r");
    if (!fp) {
        return -1;
    }
    size_t n = fread(buf, 1u, sz - 1u, fp);
    buf[n] = '\0';
    int st = pclose(fp);
    return (WIFEXITED(st) && WEXITSTATUS(st) == 0) ? (int)n : -1;
}

static int run_cmd_status(const char *cmd, char *buf, size_t sz) {
    FILE *fp = popen(cmd, "r");
    if (!fp) {
        return -1;
    }
    size_t n = fread(buf, 1u, sz - 1u, fp);
    buf[n] = '\0';
    int st = pclose(fp);
    return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
}

static int test_i18n_headers_and_cli(void) {
    /* 1. <langinfo.h> in C and C.UTF-8 locales. */
    locale_t cloc = newlocale(LC_ALL_MASK, "C", (locale_t)0);
    locale_t uloc = newlocale(LC_ALL_MASK, "C.UTF-8", (locale_t)0);
    if (!cloc || !uloc || strcmp(nl_langinfo(CODESET), "US-ASCII") != 0 ||
        strcmp(nl_langinfo_l(CODESET, uloc), "UTF-8") != 0 ||
        strcmp(nl_langinfo_l(DAY_1, cloc), "Sunday") != 0 ||
        strcmp(nl_langinfo_l(ALTMON_1, uloc), "January") != 0 ||
        strcmp(nl_langinfo(RADIXCHAR), ".") != 0 ||
        strcmp(nl_langinfo(YESEXPR), "^[yY]") != 0) {
        printf("[FAIL] langinfo checks failed\n");
        freelocale(cloc);
        freelocale(uloc);
        return -1;
    }

    /* 2. <monetary.h>: strfmon and strfmon_l formatting and E2BIG. */
    char mbuf[64] = {0};
    ssize_t mn1 =
        strfmon(mbuf, sizeof(mbuf), "[%n|%(.2n|%=0#5.2n]", 12.5, -3.25, 7.5);
    if (mn1 <= 0 || strcmp(mbuf, "[12.50|(3.25)|00007.50]") != 0) {
        printf("[FAIL] strfmon got '%s' (%ld)\n", mbuf, (long)mn1);
        freelocale(cloc);
        freelocale(uloc);
        return -1;
    }
    ssize_t mn2 = strfmon_l(mbuf, sizeof(mbuf), uloc, "%!10.2n", 42.0);
    errno = 0;
    ssize_t mn3 = strfmon(mbuf, 3u, "%n", 1234.56);
    if (mn2 != 10 || mn3 != -1 || errno != E2BIG) {
        printf("[FAIL] strfmon_l/E2BIG failed mn2=%ld mn3=%ld errno=%d\n",
               (long)mn2, (long)mn3, errno);
        freelocale(cloc);
        freelocale(uloc);
        return -1;
    }
    freelocale(cloc);
    freelocale(uloc);

    /* 3. <iconv.h>: UTF-8 <-> ISO-8859-1, UTF-16LE surrogate, //TRANSLIT. */
    iconv_t cd = iconv_open("ISO-8859-1", "UTF-8");
    if (cd == (iconv_t)-1) {
        printf("[FAIL] iconv_open UTF-8->ISO-8859-1 failed\n");
        return -1;
    }
    char in_u8[] = "caf\xC3\xA9";
    char out_l1[16] = {0};
    char *ip = in_u8;
    char *op = out_l1;
    size_t il = 5u;
    size_t ol = sizeof(out_l1);
    if (iconv(cd, &ip, &il, &op, &ol) != 0u || il != 0u ||
        (size_t)(op - out_l1) != 4u || (unsigned char)out_l1[3] != 0xE9u) {
        printf("[FAIL] iconv UTF-8->ISO-8859-1 failed\n");
        (void)iconv_close(cd);
        return -1;
    }
    (void)iconv_close(cd);

    iconv_t cd16 = iconv_open("UTF-16LE", "UTF-8");
    iconv_t cd8 = iconv_open("UTF-8", "UTF-16LE");
    char emoji_u8[] = "\xF0\x9F\x98\x80";
    char buf16[16] = {0};
    char back8[16] = {0};
    ip = emoji_u8;
    op = buf16;
    il = 4u;
    ol = sizeof(buf16);
    size_t r1 = iconv(cd16, &ip, &il, &op, &ol);
    size_t len16 = (size_t)(op - buf16);
    ip = buf16;
    op = back8;
    il = len16;
    ol = sizeof(back8);
    size_t r2 = iconv(cd8, &ip, &il, &op, &ol);
    (void)iconv_close(cd16);
    (void)iconv_close(cd8);
    if (r1 != 0u || r2 != 0u || len16 != 4u ||
        memcmp(back8, emoji_u8, 4u) != 0) {
        printf("[FAIL] iconv UTF-16LE surrogate round-trip failed\n");
        return -1;
    }

    iconv_t cd_tr = iconv_open("US-ASCII//TRANSLIT", "UTF-8");
    ip = in_u8;
    op = out_l1;
    il = 5u;
    ol = sizeof(out_l1);
    size_t nr = iconv(cd_tr, &ip, &il, &op, &ol);
    (void)iconv_close(cd_tr);
    if (nr != 1u || memcmp(out_l1, "caf?", 4u) != 0) {
        printf("[FAIL] iconv //TRANSLIT failed nr=%zu\n", nr);
        return -1;
    }

    /* 4. gencat CLI + <nl_types.h> catopen/catgets/catclose. */
    FILE *mf = fopen("/tmp/i18n.msg", "w");
    if (!mf) {
        printf("[FAIL] create /tmp/i18n.msg failed\n");
        return -1;
    }
    fputs("$set 1\n$quote \"\n1 \"Hello catalog\"\n2 \"Second\\tmsg\"\n", mf);
    (void)fclose(mf);
    char cap[256] = {0};
    if (run_cmd_capture("/bin/gencat /tmp/i18n.cat /tmp/i18n.msg", cap,
                        sizeof(cap)) < 0) {
        printf("[FAIL] gencat CLI failed\n");
        return -1;
    }
    nl_catd catd = catopen("/tmp/i18n.cat", 0);
    if (catd == (nl_catd)-1 ||
        strcmp(catgets(catd, 1, 1, "def"), "Hello catalog") != 0 ||
        strcmp(catgets(catd, 1, 2, "def"), "Second\tmsg") != 0 ||
        strcmp(catgets(catd, 1, 99, "fallback"), "fallback") != 0 ||
        catclose(catd) != 0) {
        printf("[FAIL] catopen/catgets/catclose failed\n");
        return -1;
    }

    /* 5. msgfmt CLI + <libintl.h> + gettext/ngettext CLIs. */
    (void)mkdir("/tmp/lc", 0755u);
    (void)mkdir("/tmp/lc/fr", 0755u);
    (void)mkdir("/tmp/lc/fr/LC_MESSAGES", 0755u);
    FILE *pf = fopen("/tmp/i18n.po", "w");
    if (!pf) {
        printf("[FAIL] create /tmp/i18n.po failed\n");
        return -1;
    }
    fputs("msgid \"\"\n"
          "msgstr \"Content-Type: text/plain; charset=UTF-8\\n\"\n"
          "\"Plural-Forms: nplurals=2; plural=(n != 1);\\n\"\n\n"
          "msgid \"hello\"\n"
          "msgstr \"bonjour\"\n\n"
          "msgid \"item\"\n"
          "msgid_plural \"items\"\n"
          "msgstr[0] \"article\"\n"
          "msgstr[1] \"articles\"\n",
          pf);
    (void)fclose(pf);

    if (run_cmd_capture(
            "/bin/msgfmt -o /tmp/lc/fr/LC_MESSAGES/demo.mo /tmp/i18n.po", cap,
            sizeof(cap)) < 0) {
        printf("[FAIL] msgfmt CLI failed\n");
        return -1;
    }
    if (!bindtextdomain("demo", "/tmp/lc") || !textdomain("demo") ||
        !bind_textdomain_codeset("demo", "UTF-8")) {
        printf("[FAIL] textdomain/bindtextdomain failed\n");
        return -1;
    }
    locale_t frloc = newlocale(LC_ALL_MASK, "fr_FR.UTF-8", (locale_t)0);
    locale_t c2 = newlocale(LC_ALL_MASK, "C", (locale_t)0);
    if (!frloc || !c2 || strcmp(gettext_l("hello", frloc), "bonjour") != 0 ||
        strcmp(dgettext_l("demo", "hello", frloc), "bonjour") != 0 ||
        strcmp(dcgettext_l("demo", "hello", LC_MESSAGES, frloc), "bonjour") !=
            0 ||
        strcmp(gettext_l("hello", c2), "hello") != 0 ||
        strcmp(ngettext_l("item", "items", 1ul, frloc), "article") != 0 ||
        strcmp(dngettext_l("demo", "item", "items", 5ul, frloc), "articles") !=
            0 ||
        strcmp(dcngettext_l("demo", "item", "items", 5ul, LC_MESSAGES, frloc),
               "articles") != 0) {
        printf("[FAIL] libintl *_l translation checks failed\n");
        freelocale(frloc);
        freelocale(c2);
        return -1;
    }
    locale_t prev = uselocale(frloc);
    int g_ok =
        strcmp(gettext("hello"), "bonjour") == 0 &&
        strcmp(dgettext("demo", "hello"), "bonjour") == 0 &&
        strcmp(dcgettext("demo", "hello", LC_MESSAGES), "bonjour") == 0 &&
        strcmp(ngettext("item", "items", 1ul), "article") == 0 &&
        strcmp(dngettext("demo", "item", "items", 2ul), "articles") == 0 &&
        strcmp(dcngettext("demo", "item", "items", 2ul, LC_MESSAGES),
               "articles") == 0;
    (void)uselocale(prev);
    freelocale(frloc);
    freelocale(c2);
    if (!g_ok) {
        printf("[FAIL] libintl thread-locale gettext/ngettext failed\n");
        return -1;
    }

    /* 6. CLI verification for gettext, ngettext, iconv, locale, localedef. */
    if (run_cmd_capture("LC_ALL=fr_FR.UTF-8 TEXTDOMAINDIR=/tmp/lc "
                        "/bin/gettext demo hello",
                        cap, sizeof(cap)) < 0 ||
        strcmp(cap, "bonjour") != 0) {
        printf("[FAIL] gettext CLI got '%s'\n", cap);
        return -1;
    }
    if (run_cmd_capture("LC_ALL=fr_FR.UTF-8 TEXTDOMAINDIR=/tmp/lc "
                        "/bin/ngettext demo item items 3",
                        cap, sizeof(cap)) < 0 ||
        strcmp(cap, "articles") != 0) {
        printf("[FAIL] ngettext CLI got '%s'\n", cap);
        return -1;
    }
    if (run_cmd_capture("echo hello | /bin/iconv -f UTF-8 -t US-ASCII", cap,
                        sizeof(cap)) < 0 ||
        strncmp(cap, "hello", 5u) != 0) {
        printf("[FAIL] iconv CLI got '%s'\n", cap);
        return -1;
    }
    if (run_cmd_capture("/bin/locale -a", cap, sizeof(cap)) < 0 ||
        !strstr(cap, "C.UTF-8")) {
        printf("[FAIL] locale -a CLI got '%s'\n", cap);
        return -1;
    }
    FILE *lf = fopen("/tmp/i18n.loc", "w");
    if (!lf) {
        return -1;
    }
    fputs("LC_CTYPE\nEND LC_CTYPE\n", lf);
    (void)fclose(lf);
    if (run_cmd_capture("/bin/localedef -i /tmp/i18n.loc /tmp/i18n.out", cap,
                        sizeof(cap)) < 0) {
        printf("[FAIL] localedef CLI failed\n");
        return -1;
    }

    (void)unlink("/tmp/i18n.msg");
    (void)unlink("/tmp/i18n.cat");
    (void)unlink("/tmp/i18n.po");
    (void)unlink("/tmp/i18n.loc");
    (void)unlink("/tmp/i18n.out");
    (void)unlink("/tmp/lc/fr/LC_MESSAGES/demo.mo");
    (void)rmdir("/tmp/lc/fr/LC_MESSAGES");
    (void)rmdir("/tmp/lc/fr");
    (void)rmdir("/tmp/lc");

    printf("[OK] <langinfo.h>, <monetary.h>, <nl_types.h>, <iconv.h>, "
           "<libintl.h>, and i18n CLIs verified\n");
    return 0;
}

static int test_dlfcn_et_dyn(void) {
    /* 1. Initial dlerror is NULL; bad mode and missing file set + clear it. */
    (void)dlerror();
    if (dlerror() != NULL || dlopen("libdltest.so", 0) != NULL ||
        dlerror() == NULL || dlerror() != NULL) {
        printf("[FAIL] dlfcn invalid-mode/dlerror semantics failed\n");
        return -1;
    }
    if (dlopen("/boot/no_such_lib.so", RTLD_NOW) != NULL || dlerror() == NULL ||
        dlerror() != NULL) {
        printf("[FAIL] dlfcn missing-file error failed\n");
        return -1;
    }

    /* 2. Load real ET_DYN shared object from /boot with W^X mprotect. */
    void *h = dlopen("libdltest.so", RTLD_NOW | RTLD_GLOBAL);
    if (!h) {
        printf("[FAIL] dlopen libdltest.so failed: %s\n", dlerror());
        return -1;
    }

    typedef int (*add_fn_t)(int, int);
    typedef int (*reloc_fn_t)(int);
    typedef int (*slen_fn_t)(const char *);
    typedef const char *(*greet_fn_t)(void);
    typedef void (*dtor_reg_fn_t)(int *);

    int *ctor_ran = (int *)dlsym(h, "dl_ctor_ran");
    add_fn_t add_fn = (add_fn_t)(uintptr_t)dlsym(h, "dl_add");
    reloc_fn_t reloc_fn = (reloc_fn_t)(uintptr_t)dlsym(h, "dl_call_reloc");
    slen_fn_t slen_fn = (slen_fn_t)(uintptr_t)dlsym(h, "dl_use_host_strlen");
    greet_fn_t greet_fn = (greet_fn_t)(uintptr_t)dlsym(h, "dl_greeting");
    dtor_reg_fn_t set_dtor =
        (dtor_reg_fn_t)(uintptr_t)dlsym(h, "dl_set_dtor_flag");

    if (!ctor_ran || *ctor_ran != 42 || !add_fn || add_fn(19, 23) != 42 ||
        !reloc_fn || reloc_fn(7) != 49 || !slen_fn ||
        slen_fn("microkernel") != 11 || !greet_fn ||
        strcmp(greet_fn(), "hello-from-et-dyn") != 0 || !set_dtor) {
        printf("[FAIL] dlfcn symbol calls/relocations/ctor failed\n");
        (void)dlclose(h);
        return -1;
    }

    /* 3. RTLD_DEFAULT, dlopen(NULL), and missing symbol error. */
    void *self_h = dlopen(NULL, RTLD_LAZY);
    if (!self_h || dlsym(RTLD_DEFAULT, "dl_add") != (void *)(uintptr_t)add_fn ||
        dlsym(self_h, "dl_add") != (void *)(uintptr_t)add_fn ||
        dlclose(self_h) != 0) {
        printf("[FAIL] dlfcn RTLD_DEFAULT/self handle lookup failed\n");
        (void)dlclose(h);
        return -1;
    }
    if (dlsym(h, "no_such_symbol") != NULL || dlerror() == NULL ||
        dlerror() != NULL) {
        printf("[FAIL] dlfcn missing symbol error failed\n");
        (void)dlclose(h);
        return -1;
    }

    /* 4. dladdr exact match, interior offset, and unmapped address. */
    Dl_info_t info = {0};
    const char *interior = ((const char *)(uintptr_t)add_fn) + 2;
    if (dladdr((const void *)(uintptr_t)add_fn, &info) == 0 ||
        !info.dli_fname || !strstr(info.dli_fname, "libdltest.so") ||
        !info.dli_fbase || !info.dli_sname ||
        strcmp(info.dli_sname, "dl_add") != 0 ||
        info.dli_saddr != (void *)(uintptr_t)add_fn) {
        printf("[FAIL] dladdr exact symbol lookup failed\n");
        (void)dlclose(h);
        return -1;
    }
    memset(&info, 0, sizeof(info));
    if (dladdr(interior, &info) == 0 || !info.dli_sname ||
        strcmp(info.dli_sname, "dl_add") != 0 ||
        dladdr((const void *)(uintptr_t)0x1234u, &info) != 0) {
        printf("[FAIL] dladdr interior/unmapped check failed\n");
        (void)dlclose(h);
        return -1;
    }

    /* 5. Refcounting and DT_FINI_ARRAY destructor on final dlclose. */
    int dtor_flag = 0;
    set_dtor(&dtor_flag);
    void *h2 = dlopen("/boot/libdltest.so", RTLD_LAZY);
    if (h2 != h || dlclose(h2) != 0 || dtor_flag != 0) {
        printf("[FAIL] dlfcn refcount check failed flag=%d\n", dtor_flag);
        (void)dlclose(h);
        return -1;
    }
    if (dlclose(h) != 0 || dtor_flag != 99) {
        printf("[FAIL] dlfcn final dlclose/destructor failed flag=%d\n",
               dtor_flag);
        return -1;
    }

    printf("[OK] <dlfcn.h> ET_DYN W^X loader, relocations, dladdr, and "
           "ctor/dtor verified\n");
    return 0;
}

static int test_vdevs_syslog_crypt_and_xsi(void) {
    /* 1. /dev/null, /dev/zero, and /dev/urandom virtual character devices. */
    int nfd = open("/dev/null", O_RDWR | O_CLOEXEC);
    struct stat st = {0};
    char buf[32] = {0};
    if (nfd < 0 || fstat(nfd, &st) != 0 || !S_ISCHR(st.st_mode) ||
        write(nfd, "discard", 7u) != 7 || read(nfd, buf, sizeof(buf)) != 0) {
        printf("[FAIL] /dev/null failed\n");
        if (nfd >= 0) {
            (void)close(nfd);
        }
        return -1;
    }
    (void)close(nfd);

    int zfd = open("/dev/zero", O_RDONLY | O_CLOEXEC);
    memset(buf, 0x5A, sizeof(buf));
    if (zfd < 0 || read(zfd, buf, 16u) != 16 || buf[0] != 0 || buf[15] != 0) {
        printf("[FAIL] /dev/zero failed\n");
        if (zfd >= 0) {
            (void)close(zfd);
        }
        return -1;
    }
    (void)close(zfd);

    int ufd = open("/dev/urandom", O_RDONLY | O_CLOEXEC);
    unsigned char r1[32] = {0};
    unsigned char r2[32] = {0};
    if (ufd < 0 || read(ufd, r1, sizeof(r1)) != 32 ||
        read(ufd, r2, sizeof(r2)) != 32 || memcmp(r1, r2, sizeof(r1)) == 0) {
        printf("[FAIL] /dev/urandom failed\n");
        if (ufd >= 0) {
            (void)close(ufd);
        }
        return -1;
    }
    (void)close(ufd);

    /* 2. <syslog.h>: openlog, setlogmask, syslog, closelog. */
    (void)unlink("/tmp/syslog");
    openlog("utilstest", LOG_PID, LOG_DAEMON);
    (void)setlogmask(LOG_UPTO(LOG_INFO));
    syslog(LOG_DEBUG, "filtered-out");
    syslog(LOG_INFO, "hello-%d", 56);
    closelog();
    int lfd = open("/tmp/syslog", O_RDONLY | O_CLOEXEC);
    char lbuf[256] = {0};
    ssize_t ln = (lfd >= 0) ? read(lfd, lbuf, sizeof(lbuf) - 1u) : -1;
    if (lfd >= 0) {
        (void)close(lfd);
    }
    (void)unlink("/tmp/syslog");
    if (ln <= 0 || !strstr(lbuf, "hello-56") || strstr(lbuf, "filtered-out")) {
        printf("[FAIL] syslog output mismatch '%s'\n", lbuf);
        return -1;
    }

    /* 3. crypt() salted SHA-256 and 2-char salt hashing. */
    char h1[96] = {0};
    const char *c1 = crypt("secret", "$5$testsalt$");
    if (!c1 || strncmp(c1, "$5$testsalt$", 12u) != 0) {
        printf("[FAIL] crypt($5$) failed\n");
        return -1;
    }
    (void)strlcpy(h1, c1, sizeof(h1));
    const char *c2 = crypt("secret", h1);
    if (!c2 || strcmp(c2, h1) != 0) {
        printf("[FAIL] crypt verification match failed\n");
        return -1;
    }
    const char *c3 = crypt("wrong", h1);
    if (!c3 || strcmp(c3, h1) == 0) {
        printf("[FAIL] crypt verification reject failed\n");
        return -1;
    }
    const char *c4 = crypt("secret", "ab");
    if (!c4 || strncmp(c4, "ab", 2u) != 0 || strlen(c4) != 13u) {
        printf("[FAIL] crypt(2-char) failed\n");
        return -1;
    }

    /* 4. gettimeofday, utimes/futimes, readv/writev, getrusage. */
    struct timeval tv = {0, 0};
    if (gettimeofday(&tv, NULL) != 0 || tv.tv_usec < 0 ||
        tv.tv_usec >= 1000000L) {
        printf("[FAIL] gettimeofday failed\n");
        return -1;
    }
    int tfd =
        open("/tmp/ut_test", O_RDWR | O_CREAT | O_TRUNC | O_CLOEXEC, 0644u);
    struct timeval utv[2] = {{1700000000L, 123000L}, {1700000100L, 456000L}};
    if (tfd < 0 || futimes(tfd, utv) != 0 || fstat(tfd, &st) != 0 ||
        st.st_mtim.tv_sec != 1700000100L) {
        printf("[FAIL] futimes failed\n");
        if (tfd >= 0) {
            (void)close(tfd);
        }
        (void)unlink("/tmp/ut_test");
        return -1;
    }
    (void)close(tfd);
    utv[1].tv_sec = 1700000200L;
    if (utimes("/tmp/ut_test", utv) != 0 || stat("/tmp/ut_test", &st) != 0 ||
        st.st_mtim.tv_sec != 1700000200L) {
        printf("[FAIL] utimes failed\n");
        (void)unlink("/tmp/ut_test");
        return -1;
    }
    (void)unlink("/tmp/ut_test");

    int pfd[2] = {-1, -1};
    if (pipe2(pfd, O_CLOEXEC) != 0) {
        return -1;
    }
    char w1[] = "AB";
    char w2[] = "CDE";
    struct iovec wv[2] = {{w1, 2u}, {w2, 3u}};
    char r_a[3] = {0};
    char r_b[4] = {0};
    struct iovec rv[2] = {{r_a, 2u}, {r_b, 3u}};
    if (writev(pfd[1], wv, 2) != 5 || readv(pfd[0], rv, 2) != 5 ||
        strcmp(r_a, "AB") != 0 || strcmp(r_b, "CDE") != 0) {
        printf("[FAIL] readv/writev failed\n");
        (void)close(pfd[0]);
        (void)close(pfd[1]);
        return -1;
    }
    (void)close(pfd[0]);
    (void)close(pfd[1]);

    struct rusage ru = {{0, 0}, {0, 0}};
    if (getrusage(RUSAGE_SELF, &ru) != 0) {
        printf("[FAIL] getrusage failed\n");
        return -1;
    }

    /* 5. pw/gr iterators, setresuid/setresgid, getgrouplist, chroot. */
    setpwent();
    int saw_sshd = 0;
    struct passwd *pw = NULL;
    while ((pw = getpwent()) != NULL) {
        if (strcmp(pw->pw_name, "sshd") == 0 && pw->pw_passwd && pw->pw_gecos) {
            saw_sshd = 1;
        }
    }
    endpwent();
    setgrent();
    int gr_count = 0;
    while (getgrent() != NULL) {
        gr_count++;
    }
    endgrent();
    gid_t gl[8];
    int ngl = 8;
    if (!saw_sshd || gr_count < 3 || getgrouplist("root", 0u, gl, &ngl) < 1 ||
        initgroups("root", 0u) != 0 ||
        setresuid((uid_t)-1, (uid_t)-1, (uid_t)-1) != 0 ||
        setresgid((gid_t)-1, (gid_t)-1, (gid_t)-1) != 0 ||
        chroot("/tmp") != 0 || chdir("/") != 0) {
        printf("[FAIL] XSI pwd/grp/cred/chroot check failed\n");
        return -1;
    }

    printf("[OK] /dev/null, /dev/urandom, syslog, crypt, and XSI/OpenSSH libc "
           "APIs verified\n");
    return 0;
}

static int test_getent_nsswitch_locale(void) {
    char cap[1024];
    char linkbuf[64];

    /* Verify /usr/bin/getent symlink target. */
    ssize_t ln = readlink("/usr/bin/getent", linkbuf, sizeof(linkbuf) - 1u);
    if (ln <= 0) {
        printf("[FAIL] readlink(/usr/bin/getent) failed\n");
        return -1;
    }
    linkbuf[(size_t)ln] = '\0';
    if (strcmp(linkbuf, "/boot/getent") != 0) {
        printf("[FAIL] /usr/bin/getent -> '%s'\n", linkbuf);
        return -1;
    }

    /* Direct libc NSS lookups and full table enumeration. */
    struct passwd *pw = getpwnam("root");
    if (pw == NULL || strcmp(pw->pw_name, "root") != 0 || pw->pw_uid != 0u ||
        strcmp(pw->pw_dir, "/") != 0 || strcmp(pw->pw_shell, "/boot/sh") != 0) {
        printf("[FAIL] getpwnam(root) failed\n");
        return -1;
    }
    struct passwd *nobody = getpwnam("nobody");
    if (nobody == NULL || nobody->pw_uid != 65534u) {
        printf("[FAIL] getpwnam(nobody) failed\n");
        return -1;
    }
    struct group *gr = getgrnam("wheel");
    if (gr == NULL || gr->gr_gid != 10u || gr->gr_mem[0] == NULL ||
        strcmp(gr->gr_mem[0], "root") != 0) {
        printf("[FAIL] getgrnam(wheel) failed\n");
        return -1;
    }
    struct addrinfo hints = {0};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    struct addrinfo *ai = NULL;
    if (getaddrinfo("microkernel", NULL, &hints, &ai) != 0 || ai == NULL ||
        ai->ai_family != AF_INET) {
        printf("[FAIL] getaddrinfo(microkernel) failed\n");
        freeaddrinfo(ai);
        return -1;
    }
    freeaddrinfo(ai);
    struct servent *se = getservbyname("ssh", "tcp");
    if (se == NULL || ntohs((uint16_t)se->s_port) != 22u ||
        strcmp(se->s_proto, "tcp") != 0) {
        printf("[FAIL] getservbyname(ssh, tcp) failed\n");
        return -1;
    }
    struct protoent *pe = getprotobyname("tcp");
    if (pe == NULL || pe->p_proto != IPPROTO_TCP) {
        printf("[FAIL] getprotobyname(tcp) failed\n");
        return -1;
    }

    setpwent();
    int n = 0;
    while (getpwent() != NULL) {
        n++;
    }
    endpwent();
    if (n != 3) {
        printf("[FAIL] getpwent count %d != 3\n", n);
        return -1;
    }
    setgrent();
    n = 0;
    while (getgrent() != NULL) {
        n++;
    }
    endgrent();
    if (n != 4) {
        printf("[FAIL] getgrent count %d != 4\n", n);
        return -1;
    }
    sethostent(0);
    n = 0;
    while (gethostent() != NULL) {
        n++;
    }
    endhostent();
    if (n != 5) {
        printf("[FAIL] gethostent count %d != 5\n", n);
        return -1;
    }
    setservent(0);
    n = 0;
    while (getservent() != NULL) {
        n++;
    }
    endservent();
    if (n != 14) {
        printf("[FAIL] getservent count %d != 14\n", n);
        return -1;
    }
    setprotoent(0);
    n = 0;
    while (getprotoent() != NULL) {
        n++;
    }
    endprotoent();
    if (n != 6) {
        printf("[FAIL] getprotoent count %d != 6\n", n);
        return -1;
    }

    /* /usr/bin/getent CLI lookups (name, numeric, and multi-key). */
    if (run_cmd_capture("/usr/bin/getent passwd root nobody", cap,
                        sizeof(cap)) < 0 ||
        strstr(cap, "root:*:0:0:root:/:/boot/sh") == NULL ||
        strstr(cap, "nobody:*:65534:65534:") == NULL) {
        printf("[FAIL] getent passwd root nobody got '%s'\n", cap);
        return -1;
    }
    if (run_cmd_capture("/usr/bin/getent passwd 0", cap, sizeof(cap)) < 0 ||
        strstr(cap, "root:*:0:0:root:/:/boot/sh") == NULL) {
        printf("[FAIL] getent passwd 0 got '%s'\n", cap);
        return -1;
    }
    if (run_cmd_capture("/usr/bin/getent group wheel", cap, sizeof(cap)) < 0 ||
        strstr(cap, "wheel:x:10:root") == NULL) {
        printf("[FAIL] getent group wheel got '%s'\n", cap);
        return -1;
    }
    if (run_cmd_capture("/usr/bin/getent hosts localhost", cap, sizeof(cap)) <
            0 ||
        strstr(cap, "127.0.0.1 localhost") == NULL ||
        strstr(cap, "::1 localhost") == NULL) {
        printf("[FAIL] getent hosts localhost got '%s'\n", cap);
        return -1;
    }
    if (run_cmd_capture("/usr/bin/getent services ssh/tcp 22/tcp", cap,
                        sizeof(cap)) < 0 ||
        strstr(cap, "ssh 22/tcp") == NULL) {
        printf("[FAIL] getent services ssh/tcp got '%s'\n", cap);
        return -1;
    }
    if (run_cmd_capture("/usr/bin/getent protocols tcp 6", cap, sizeof(cap)) <
            0 ||
        strstr(cap, "tcp 6") == NULL) {
        printf("[FAIL] getent protocols tcp got '%s'\n", cap);
        return -1;
    }

    /* /usr/bin/getent full table enumeration for all five databases. */
    if (run_cmd_capture("/usr/bin/getent passwd", cap, sizeof(cap)) < 0 ||
        strstr(cap, "sshd:*:22:22:") == NULL) {
        printf("[FAIL] getent passwd enum got '%s'\n", cap);
        return -1;
    }
    if (run_cmd_capture("/usr/bin/getent group", cap, sizeof(cap)) < 0 ||
        strstr(cap, "nogroup:x:65534:") == NULL) {
        printf("[FAIL] getent group enum got '%s'\n", cap);
        return -1;
    }
    if (run_cmd_capture("/usr/bin/getent hosts", cap, sizeof(cap)) < 0 ||
        strstr(cap, "10.0.2.15 microkernel") == NULL) {
        printf("[FAIL] getent hosts enum got '%s'\n", cap);
        return -1;
    }
    if (run_cmd_capture("/usr/bin/getent services", cap, sizeof(cap)) < 0 ||
        strstr(cap, "https 443/tcp") == NULL) {
        printf("[FAIL] getent services enum got '%s'\n", cap);
        return -1;
    }
    if (run_cmd_capture("/usr/bin/getent protocols", cap, sizeof(cap)) < 0 ||
        strstr(cap, "udp 17") == NULL) {
        printf("[FAIL] getent protocols enum got '%s'\n", cap);
        return -1;
    }

    /* /usr/bin/getent exit codes: 2 for missing key, 1 for unknown DB. */
    if (run_cmd_status("/usr/bin/getent passwd nosuchuser", cap, sizeof(cap)) !=
        2) {
        printf("[FAIL] getent passwd nosuchuser expected exit 2\n");
        return -1;
    }
    if (run_cmd_status("/usr/bin/getent baddb root 2>/dev/null", cap,
                       sizeof(cap)) != 1) {
        printf("[FAIL] getent baddb root expected exit 1\n");
        return -1;
    }

    /* /etc/nsswitch.conf small files defaults installed by vfsserv. */
    FILE *fp = fopen("/etc/nsswitch.conf", "r");
    if (fp == NULL) {
        printf("[FAIL] /etc/nsswitch.conf missing\n");
        return -1;
    }
    char conf[256];
    size_t n2 = fread(conf, 1u, sizeof(conf) - 1u, fp);
    conf[n2] = '\0';
    (void)fclose(fp);
    if (strstr(conf, "passwd: files") == NULL ||
        strstr(conf, "group: files") == NULL ||
        strstr(conf, "hosts: files") == NULL ||
        strstr(conf, "services: files") == NULL ||
        strstr(conf, "protocols: files") == NULL) {
        printf("[FAIL] /etc/nsswitch.conf invalid: '%s'\n", conf);
        return -1;
    }

    /* Static libc.a setlocale and nl_langinfo for C and C.UTF-8. */
    if (setlocale(LC_ALL, "C.UTF-8") == NULL || nl_langinfo(CODESET) == NULL ||
        strcmp(nl_langinfo(CODESET), "UTF-8") != 0) {
        printf("[FAIL] libc.a setlocale C.UTF-8 failed\n");
        return -1;
    }
    if (setlocale(LC_ALL, "C") == NULL || nl_langinfo(CODESET) == NULL ||
        strcmp(nl_langinfo(CODESET), "US-ASCII") != 0) {
        printf("[FAIL] libc.a setlocale C failed\n");
        return -1;
    }
    if (setlocale(LC_ALL, "POSIX") == NULL ||
        setlocale(LC_CTYPE, "C.UTF-8") == NULL ||
        setlocale(LC_ALL, NULL) == NULL || setlocale(LC_ALL, "C") == NULL) {
        printf("[FAIL] libc.a setlocale POSIX/LC_CTYPE/query failed\n");
        return -1;
    }

    /* Dynamic libc.so setlocale and nl_langinfo via dynamic /bin/locale. */
    if (run_cmd_capture("LC_ALL=C.UTF-8 /bin/locale -k charmap", cap,
                        sizeof(cap)) < 0 ||
        strstr(cap, "charmap=\"UTF-8\"") == NULL) {
        printf("[FAIL] libc.so locale C.UTF-8 got '%s'\n", cap);
        return -1;
    }
    if (run_cmd_capture("LC_ALL=C /bin/locale -k charmap", cap, sizeof(cap)) <
            0 ||
        strstr(cap, "charmap=\"US-ASCII\"") == NULL) {
        printf("[FAIL] libc.so locale C got '%s'\n", cap);
        return -1;
    }

    printf("[OK] getent, nsswitch.conf, and C/C.UTF-8 locale verified\n");
    return 0;
}

struct cat_run {
    int status;
    size_t out_len;
    char out[512];
    char err[256];
};

static void nap_ms(long ms) {
    struct timespec ts = {.tv_sec = ms / 1000L,
                          .tv_nsec = (ms % 1000L) * 1000000L};
    (void)clock_nanosleep(CLOCK_MONOTONIC, 0, &ts, NULL);
}

/* Run /bin/cat with pipes on stdin, stdout, and stderr. */
static int run_cat(char *const argv[], const char *input, struct cat_run *res) {
    int in_p[2] = {-1, -1};
    int out_p[2] = {-1, -1};
    int err_p[2] = {-1, -1};
    if (pipe2(in_p, O_CLOEXEC) != 0 || pipe2(out_p, O_CLOEXEC) != 0 ||
        pipe2(err_p, O_CLOEXEC) != 0) {
        return -1;
    }
    res->status = -1;
    res->out_len = 0u;
    res->out[0] = '\0';
    res->err[0] = '\0';
    pid_t pid = fork();
    if (pid < 0) {
        return -1;
    }
    if (pid == 0) {
        (void)dup2(in_p[0], STDIN_FILENO);
        (void)dup2(out_p[1], STDOUT_FILENO);
        (void)dup2(err_p[1], STDERR_FILENO);
        (void)close(in_p[0]);
        (void)close(in_p[1]);
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        (void)execv("/bin/cat", argv);
        _exit(127);
    }
    (void)close(in_p[0]);
    (void)close(out_p[1]);
    (void)close(err_p[1]);
    if (input != NULL) {
        size_t left = strlen(input);
        const char *p = input;
        while (left > 0u) {
            ssize_t w = write(in_p[1], p, left);
            if (w <= 0) {
                break;
            }
            p += w;
            left -= (size_t)w;
        }
    }
    (void)close(in_p[1]);
    size_t n = 0;
    while (n < sizeof(res->out) - 1u) {
        ssize_t got = read(out_p[0], res->out + n, sizeof(res->out) - 1u - n);
        if (got <= 0) {
            break;
        }
        n += (size_t)got;
    }
    res->out_len = n;
    res->out[n] = '\0';
    size_t e = 0;
    while (e < sizeof(res->err) - 1u) {
        ssize_t got = read(err_p[0], res->err + e, sizeof(res->err) - 1u - e);
        if (got <= 0) {
            break;
        }
        e += (size_t)got;
    }
    res->err[e] = '\0';
    (void)close(out_p[0]);
    (void)close(err_p[0]);
    int st = 0;
    if (waitpid(pid, &st, 0) != pid) {
        return -1;
    }
    res->status = WIFEXITED(st) ? WEXITSTATUS(st) : -1;
    return 0;
}

static int write_text_file(const char *path, const char *text) {
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644u);
    if (fd < 0) {
        return -1;
    }
    ssize_t w = write(fd, text, strlen(text));
    (void)close(fd);
    return (w == (ssize_t)strlen(text)) ? 0 : -1;
}

static int test_cat_utility(void) {
    struct cat_run r = {0};
    char *argv_stdin[] = {"cat", NULL};
    char *argv_files[] = {"cat", "/tmp/cat_a.txt", "/tmp/cat_b.txt", NULL};
    char *argv_mid[] = {"cat", "/tmp/cat_a.txt", "-", "/tmp/cat_b.txt", NULL};
    char *argv_dash2[] = {"cat", "-", "-", NULL};

    if (write_text_file("/tmp/cat_a.txt", "alpha\n") != 0 ||
        write_text_file("/tmp/cat_b.txt", "beta\ngamma\n") != 0) {
        printf("[FAIL] cat fixture write failed\n");
        return -1;
    }

    /* 1. No operands read stdin and write only input bytes to stdout. */
    if (run_cat(argv_stdin, "from-stdin\n", &r) != 0 || r.status != 0 ||
        strcmp(r.out, "from-stdin\n") != 0 || r.err[0] != '\0') {
        printf("[FAIL] cat stdin run st=%d out='%s' err='%s'\n", r.status,
               r.out, r.err);
        return -1;
    }

    /* 2. File operands concatenate in sequence. */
    if (run_cat(argv_files, NULL, &r) != 0 || r.status != 0 ||
        strcmp(r.out, "alpha\nbeta\ngamma\n") != 0 || r.err[0] != '\0') {
        printf("[FAIL] cat file operands st=%d out='%s'\n", r.status, r.out);
        return -1;
    }

    /* 3. '-' reads stdin in sequence and keeps one open stdin. */
    if (run_cat(argv_mid, "mid\n", &r) != 0 || r.status != 0 ||
        strcmp(r.out, "alpha\nmid\nbeta\ngamma\n") != 0) {
        printf("[FAIL] cat mid-dash operand st=%d out='%s'\n", r.status, r.out);
        return -1;
    }
    if (run_cat(argv_dash2, "xy", &r) != 0 || r.status != 0 ||
        strcmp(r.out, "xy") != 0) {
        printf("[FAIL] cat repeated dash st=%d out='%s'\n", r.status, r.out);
        return -1;
    }

    /* 3b. Binary input including NUL bytes copies unchanged. */
    static const char bin_data[4] = {'a', '\0', 'b', '\n'};
    int bfd = open("/tmp/cat_bin.dat", O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC,
                   0644u);
    if (bfd < 0 || write(bfd, bin_data, sizeof(bin_data)) != 4) {
        if (bfd >= 0) {
            (void)close(bfd);
        }
        printf("[FAIL] cat binary fixture write failed\n");
        return -1;
    }
    (void)close(bfd);
    char *argv_bin[] = {"cat", "/tmp/cat_bin.dat", NULL};
    if (run_cat(argv_bin, NULL, &r) != 0 || r.status != 0 ||
        r.out_len != sizeof(bin_data) ||
        memcmp(r.out, bin_data, sizeof(bin_data)) != 0) {
        printf("[FAIL] cat binary NUL copy st=%d len=%zu\n", r.status,
               r.out_len);
        (void)unlink("/tmp/cat_bin.dat");
        return -1;
    }
    (void)unlink("/tmp/cat_bin.dat");

    printf("[OK] cat utility operands, stdin, and exit status verified\n");

    /* 4. -u option and unbuffered FIFO writes without delay. */
    char *argv_u[] = {"cat", "-u", "/tmp/cat_a.txt", NULL};
    if (run_cat(argv_u, NULL, &r) != 0 || r.status != 0 ||
        strcmp(r.out, "alpha\n") != 0) {
        printf("[FAIL] cat -u operand run st=%d out='%s'\n", r.status, r.out);
        return -1;
    }
    (void)unlink("/tmp/cat_u.fifo");
    if (mkfifo("/tmp/cat_u.fifo", 0644u) != 0) {
        printf("[FAIL] cat FIFO mkfifo failed\n");
        return -1;
    }
    (void)unlink("/tmp/cat_u.out");
    pid_t cp = fork();
    if (cp < 0) {
        printf("[FAIL] cat FIFO fork failed\n");
        return -1;
    }
    if (cp == 0) {
        /* Let cat open the FIFO itself so the parent's blocking write-side open
         * synchronizes with cat's own open(). */
        int ofd = open("/tmp/cat_u.out", O_WRONLY | O_CREAT | O_TRUNC, 0644u);
        if (ofd < 0) {
            _exit(1);
        }
        (void)dup2(ofd, STDOUT_FILENO);
        (void)close(ofd);
        char *const cargv[] = {"cat", "-u", "/tmp/cat_u.fifo", NULL};
        (void)execv("/bin/cat", cargv);
        _exit(127);
    }
    int wfd = open("/tmp/cat_u.fifo", O_WRONLY | O_CLOEXEC);
    if (wfd < 0) {
        printf("[FAIL] cat FIFO writer open failed\n");
        (void)waitpid(cp, NULL, 0);
        return -1;
    }
    if (write(wfd, "one\n", 4) != 4) {
        printf("[FAIL] cat FIFO first write failed\n");
        (void)close(wfd);
        (void)waitpid(cp, NULL, 0);
        return -1;
    }
    nap_ms(150);
    char uout[64] = {0};
    int ufd = open("/tmp/cat_u.out", O_RDONLY | O_CLOEXEC);
    ssize_t un = (ufd >= 0) ? read(ufd, uout, sizeof(uout) - 1u) : -1;
    if (ufd >= 0) {
        (void)close(ufd);
    }
    if (un != 4 || strcmp(uout, "one\n") != 0) {
        printf("[FAIL] cat -u delayed FIFO write n=%ld out='%s'\n", (long)un,
               uout);
        (void)close(wfd);
        (void)waitpid(cp, NULL, 0);
        return -1;
    }
    (void)write(wfd, "two\n", 4);
    (void)close(wfd);
    int cst = 0;
    if (waitpid(cp, &cst, 0) != cp || !WIFEXITED(cst) ||
        WEXITSTATUS(cst) != 0) {
        printf("[FAIL] cat -u FIFO child st=0x%x\n", cst);
        return -1;
    }
    ufd = open("/tmp/cat_u.out", O_RDONLY | O_CLOEXEC);
    memset(uout, 0, sizeof(uout));
    un = (ufd >= 0) ? read(ufd, uout, sizeof(uout) - 1u) : -1;
    if (ufd >= 0) {
        (void)close(ufd);
    }
    if (un != 8 || strcmp(uout, "one\ntwo\n") != 0) {
        printf("[FAIL] cat -u FIFO full content n=%ld out='%s'\n", (long)un,
               uout);
        (void)unlink("/tmp/cat_u.fifo");
        (void)unlink("/tmp/cat_u.out");
        return -1;
    }
    (void)unlink("/tmp/cat_u.fifo");
    (void)unlink("/tmp/cat_u.out");

    /* 5. Missing file: stderr diagnostic, nonzero status, keep going. */
    char *argv_miss[] = {"cat", "/tmp/cat_a.txt", "/tmp/cat_no_such",
                         "/tmp/cat_b.txt", NULL};
    if (run_cat(argv_miss, NULL, &r) != 0 || r.status <= 0 ||
        strcmp(r.out, "alpha\nbeta\ngamma\n") != 0 ||
        !strstr(r.err, "cat_no_such")) {
        printf("[FAIL] cat missing file st=%d out='%s' err='%s'\n", r.status,
               r.out, r.err);
        return -1;
    }

    /* 6. Unknown option: diagnostic on stderr and no operand output. */
    char *argv_z[] = {"cat", "-z", "/tmp/cat_a.txt", NULL};
    if (run_cat(argv_z, NULL, &r) != 0 || r.status <= 0 || r.out[0] != '\0' ||
        r.err[0] == '\0') {
        printf("[FAIL] cat unknown option st=%d out='%s' err='%s'\n", r.status,
               r.out, r.err);
        return -1;
    }

    /* 7. '--' ends options and turns the next '-u' into a file operand. */
    char *argv_dd[] = {"cat", "--", "-u", NULL};
    if (run_cat(argv_dd, NULL, &r) != 0 || r.status <= 0 || r.out[0] != '\0') {
        printf("[FAIL] cat double-dash operand st=%d out='%s'\n", r.status,
               r.out);
        return -1;
    }

    /* 8. V1_chap08 environment variables: locale preserves byte output and
     * NLSPATH resolves catopen() diagnostic message catalogs. */
    if (write_text_file("/tmp/cat_loc.msg", "$set 1\n1 CATLOC %s: %s\n") != 0) {
        printf("[FAIL] cat NLSPATH catalog source write failed\n");
        return -1;
    }
    char gencat_out[128] = {0};
    if (run_cmd_capture("/bin/gencat /tmp/cat_loc.cat /tmp/cat_loc.msg",
                        gencat_out, sizeof(gencat_out)) != 0) {
        printf("[FAIL] cat gencat catalog build failed\n");
        (void)unlink("/tmp/cat_loc.msg");
        return -1;
    }
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    (void)setenv("NLSPATH", "/tmp/%N_loc.cat", 1);
    int env_ok = (run_cat(argv_files, NULL, &r) == 0 && r.status == 0 &&
                  strcmp(r.out, "alpha\nbeta\ngamma\n") == 0);
    char *argv_nlsmiss[] = {"cat", "/tmp/cat_no_such", NULL};
    int nls_ok = (run_cat(argv_nlsmiss, NULL, &r) == 0 && r.status > 0 &&
                  strstr(r.err, "CATLOC /tmp/cat_no_such:") != NULL);
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    (void)unsetenv("NLSPATH");
    (void)unlink("/tmp/cat_loc.msg");
    (void)unlink("/tmp/cat_loc.cat");
    if (!env_ok || !nls_ok) {
        printf("[FAIL] cat with V1_chap08 environment env=%d nls=%d err='%s'\n",
               env_ok, nls_ok, r.err);
        return -1;
    }

    /* 9. Default SIGINT action terminates cat blocked on a FIFO. */
    (void)unlink("/tmp/cat_sig.fifo");
    if (mkfifo("/tmp/cat_sig.fifo", 0644u) != 0) {
        printf("[FAIL] cat signal FIFO mkfifo failed\n");
        return -1;
    }
    pid_t sp = fork();
    if (sp < 0) {
        printf("[FAIL] cat signal fork failed\n");
        (void)unlink("/tmp/cat_sig.fifo");
        return -1;
    }
    if (sp == 0) {
        int ffd = open("/tmp/cat_sig.fifo", O_RDONLY | O_CLOEXEC);
        if (ffd < 0) {
            _exit(1);
        }
        (void)dup2(ffd, STDIN_FILENO);
        (void)close(ffd);
        char *const sargv[] = {"cat", NULL};
        (void)execv("/bin/cat", sargv);
        _exit(127);
    }
    int swfd = open("/tmp/cat_sig.fifo", O_WRONLY | O_CLOEXEC);
    if (swfd < 0) {
        printf("[FAIL] cat signal writer open failed\n");
        (void)waitpid(sp, NULL, 0);
        (void)unlink("/tmp/cat_sig.fifo");
        return -1;
    }
    nap_ms(100);
    if (kill(sp, SIGINT) != 0) {
        printf("[FAIL] cat SIGINT delivery failed\n");
        (void)close(swfd);
        (void)waitpid(sp, NULL, 0);
        (void)unlink("/tmp/cat_sig.fifo");
        return -1;
    }
    int sst = 0;
    if (waitpid(sp, &sst, 0) != sp || !WIFSIGNALED(sst) ||
        WTERMSIG(sst) != SIGINT) {
        printf("[FAIL] cat SIGINT default action st=0x%x\n", sst);
        (void)close(swfd);
        (void)unlink("/tmp/cat_sig.fifo");
        return -1;
    }
    (void)close(swfd);
    (void)unlink("/tmp/cat_sig.fifo");

    /* 10. Inherited SIG_IGN disposition lets cat keep copying stdin. */
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] cat test SIGUSR1 ignore failed\n");
        return -1;
    }
    int in_p[2] = {-1, -1};
    int out_p[2] = {-1, -1};
    if (pipe2(in_p, O_CLOEXEC) != 0 || pipe2(out_p, O_CLOEXEC) != 0) {
        printf("[FAIL] cat ignore pipes failed\n");
        return -1;
    }
    pid_t ip = fork();
    if (ip < 0) {
        printf("[FAIL] cat ignore fork failed\n");
        return -1;
    }
    if (ip == 0) {
        (void)dup2(in_p[0], STDIN_FILENO);
        (void)dup2(out_p[1], STDOUT_FILENO);
        (void)close(in_p[0]);
        (void)close(in_p[1]);
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        char *const iargv[] = {"cat", NULL};
        (void)execv("/bin/cat", iargv);
        _exit(127);
    }
    (void)close(in_p[0]);
    (void)close(out_p[1]);
    (void)write(in_p[1], "sig\n", 4);
    (void)kill(ip, SIGUSR1);
    nap_ms(100);
    (void)close(in_p[1]);
    char iout[32] = {0};
    ssize_t inn = read(out_p[0], iout, sizeof(iout) - 1u);
    (void)close(out_p[0]);
    int ist = 0;
    if (waitpid(ip, &ist, 0) != ip || !WIFEXITED(ist) ||
        WEXITSTATUS(ist) != 0 || inn != 4 || strcmp(iout, "sig\n") != 0) {
        printf("[FAIL] cat ignored SIGUSR1 st=0x%x out='%s'\n", ist, iout);
        return -1;
    }
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);

    (void)unlink("/tmp/cat_a.txt");
    (void)unlink("/tmp/cat_b.txt");
    printf("[OK] cat -u, diagnostics, environment, and signal defaults "
           "verified\n");
    return 0;
}

int main(void) {
    if (test_uname_endian_sched_times() != 0) {
        return 1;
    }
    if (test_setjmp_and_sigsetjmp() != 0) {
        return 1;
    }
    if (test_fnmatch_suite() != 0) {
        return 1;
    }
    if (test_regex_glob_wordexp_tar_cpio() != 0) {
        return 1;
    }
    if (test_i18n_headers_and_cli() != 0) {
        return 1;
    }
    if (test_dlfcn_et_dyn() != 0) {
        return 1;
    }
    if (test_atexit_qsort_bsearch_strto_getopt() != 0) {
        return 1;
    }
    if (test_alarm_rename_realpath() != 0) {
        return 1;
    }
    if (test_sysconf_tty_and_proclist() != 0) {
        return 1;
    }
    if (test_cred_pwd_grp_rlimit() != 0) {
        return 1;
    }
    if (test_vfs_links_fifo_statvfs_temp() != 0) {
        return 1;
    }
    if (test_signal_sched_process_utils() != 0) {
        return 1;
    }
    if (test_vdevs_syslog_crypt_and_xsi() != 0) {
        return 1;
    }
    if (test_getent_nsswitch_locale() != 0) {
        return 1;
    }
    if (test_cat_utility() != 0) {
        return 1;
    }
    return 0;
}
