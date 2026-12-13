/**
 * @file     test_tty.c
 * @brief    QEMU test for Ring 3 ttyserv, <termios.h>, stdin, and multi-ppoll
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/ipc.h>
#include <sys/stat.h>
#include <sys/tty.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

/* need:: VER_IPC_0006 VER_IPC_0013 VER_IPC_0019 */

static double elapsed_ms_since(const struct timespec *t0);
static int read_master_expect(int master, const char *want, size_t n);

static int g_tty_conn = -1;

static int inject_tty_bytes(const char *s, size_t n) {
    if (g_tty_conn < 0) {
        for (int tries = 0; tries < 200; tries++) {
            long ns = OpenConnection(1, 1);
            if (ns >= 0) {
                name_msg_t q = {0};
                q.type = NAME_MSG_QUERY;
                (void)strlcpy(q.path, "/dev/tty", sizeof(q.path));
                name_reply_t nr = {0};
                long r = SendMsg((int)ns, &q, sizeof(q), &nr, sizeof(nr));
                CloseConnection((int)ns);
                if (r >= 0 && nr.err == 0 && nr.pid > 0 && nr.chanid > 0) {
                    g_tty_conn = (int)OpenConnection((uint32_t)nr.pid,
                                                     (uint32_t)nr.chanid);
                    break;
                }
            }
            struct timespec d = {.tv_sec = 0, .tv_nsec = 5000000L};
            clock_nanosleep(CLOCK_MONOTONIC, 0, &d, NULL);
        }
    }
    if (g_tty_conn < 0) {
        return -1;
    }
    tty_req_t req = {0};
    tty_rep_t rep = {0};
    req.op = TTY_OP_INJECT;
    req.len = (uint32_t)n;
    memcpy(req.u.data, s, n);
    long r = SendMsg(g_tty_conn, &req, sizeof(req), &rep, sizeof(rep));
    return (r < 0 || rep.err < 0) ? -1 : 0;
}

typedef struct {
    char buf[64];
    ssize_t nread;
    double ms;
    volatile int done;
} reader_arg_t;

static void *stdin_reader_thread(void *arg) {
    reader_arg_t *ra = (reader_arg_t *)arg;
    struct timespec t0 = {0};
    (void)clock_gettime(CLOCK_MONOTONIC, &t0);
    ra->nread = read(STDIN_FILENO, ra->buf, sizeof(ra->buf) - 1u);
    if (ra->nread > 0) {
        ra->buf[ra->nread] = '\0';
    }
    ra->ms = elapsed_ms_since(&t0);
    __atomic_store_n(&ra->done, 1, __ATOMIC_RELEASE);
    return NULL;
}

typedef struct {
    int fd;
    char buf[64];
    size_t want;
    ssize_t nread;
    int err;
    volatile int done;
} fd_reader_arg_t;

static void *fd_reader_thread(void *arg) {
    fd_reader_arg_t *ra = (fd_reader_arg_t *)arg;
    errno = 0;
    ra->nread = read(ra->fd, ra->buf, ra->want);
    ra->err = (ra->nread < 0) ? errno : 0;
    __atomic_store_n(&ra->done, 1, __ATOMIC_RELEASE);
    return NULL;
}

typedef struct {
    int fd;
    const char *buf;
    size_t len;
    ssize_t nwrite;
    int err;
} fd_writer_arg_t;

static void *fd_writer_thread(void *arg) {
    fd_writer_arg_t *wa = (fd_writer_arg_t *)arg;
    errno = 0;
    wa->nwrite = write(wa->fd, wa->buf, wa->len);
    wa->err = (wa->nwrite < 0) ? errno : 0;
    return NULL;
}

typedef struct {
    const char *buf;
    size_t len;
    ssize_t nwrite;
    double ms;
} writer_arg_t;

static void *stdout_writer_thread(void *arg) {
    writer_arg_t *wa = (writer_arg_t *)arg;
    struct timespec t0 = {0};
    (void)clock_gettime(CLOCK_MONOTONIC, &t0);
    wa->nwrite = write(STDOUT_FILENO, wa->buf, wa->len);
    wa->ms = elapsed_ms_since(&t0);
    return NULL;
}

static int sleep_ms(long ms) {
    struct timespec d = {.tv_sec = ms / 1000L,
                         .tv_nsec = (ms % 1000L) * 1000000L};
    return clock_nanosleep(CLOCK_MONOTONIC, 0, &d, NULL);
}

static int test_isatty_and_termios_basics(int pipe_rfd, struct termios *orig) {
    if (isatty(STDIN_FILENO) != 1 || isatty(STDOUT_FILENO) != 1) {
        printf("[FAIL] isatty(stdin/stdout) expected 1\n");
        return 1;
    }
    errno = 0;
    if (isatty(pipe_rfd) != 0 || errno != ENOTTY) {
        printf("[FAIL] isatty(pipe) expected ENOTTY, got %d\n", errno);
        return 1;
    }
    errno = 0;
    if (isatty(-1) != 0 || errno != EBADF) {
        printf("[FAIL] isatty(-1) expected EBADF, got %d\n", errno);
        return 1;
    }

    struct termios dummy = {0};
    errno = 0;
    if (tcgetattr(pipe_rfd, &dummy) != -1 || errno != ENOTTY) {
        printf("[FAIL] tcgetattr(pipe) expected ENOTTY, got %d\n", errno);
        return 1;
    }
    if (tcgetattr(STDIN_FILENO, orig) != 0 || !(orig->c_lflag & ICANON) ||
        cfgetispeed(orig) != B115200 || cfgetospeed(orig) != B115200) {
        printf("[FAIL] tcgetattr(stdin) defaults mismatch\n");
        return 1;
    }
    struct termios copy = *orig;
    if (cfsetispeed(&copy, B9600) != 0 || cfsetospeed(&copy, B9600) != 0 ||
        cfgetispeed(&copy) != B9600 || cfgetospeed(&copy) != B9600) {
        printf("[FAIL] cfset/cfget speed mismatch\n");
        return 1;
    }
    errno = 0;
    if (tcsetattr(STDIN_FILENO, 99, orig) != -1 || errno != EINVAL) {
        printf("[FAIL] tcsetattr bad action expected EINVAL\n");
        return 1;
    }
    if (tcdrain(STDIN_FILENO) != 0 || tcflush(STDIN_FILENO, TCIFLUSH) != 0) {
        printf("[FAIL] tcdrain/tcflush failed errno=%d\n", errno);
        return 1;
    }

    int tfd = open("/dev/tty", O_RDWR | O_CLOEXEC);
    if (tfd < 0 || isatty(tfd) != 1) {
        printf("[FAIL] open(/dev/tty) failed errno=%d\n", errno);
        return 1;
    }
    struct stat st = {0};
    if (fstat(tfd, &st) != 0 || !S_ISCHR(st.st_mode)) {
        printf("[FAIL] fstat(/dev/tty) expected S_ISCHR\n");
        close(tfd);
        return 1;
    }
    errno = 0;
    if (lseek(tfd, 0, SEEK_CUR) != (off_t)-1 || errno != ESPIPE) {
        printf("[FAIL] lseek(/dev/tty) expected ESPIPE\n");
        close(tfd);
        return 1;
    }
    close(tfd);
    printf("[OK] isatty, /dev/tty, tcgetattr/tcsetattr, and speeds verified\n");
    return 0;
}

static int test_canonical_line_editing_and_blocking_read(void) {
    reader_arg_t ra = {0};
    pthread_t th;
    if (pthread_create(&th, NULL, stdin_reader_thread, &ra) != 0) {
        printf("[FAIL] pthread_create stdin_reader failed\n");
        return 1;
    }
    struct timespec d = {.tv_sec = 0, .tv_nsec = 20000000L};
    clock_nanosleep(CLOCK_MONOTONIC, 0, &d, NULL);

    /* VKILL (^U) discards "bad", VERASE (0x7F) erases 'x', ICRNL maps \r->\n.
     */
    const char input[] = "bad\x15helx\x7flo\r";
    if (inject_tty_bytes(input, sizeof(input) - 1u) != 0) {
        printf("[FAIL] TTY_OP_INJECT failed\n");
        return 1;
    }
    if (pthread_join(th, NULL) != 0 || ra.nread != 6 ||
        strcmp(ra.buf, "hello\n") != 0) {
        printf("[FAIL] canonical read got n=%ld buf='%s'\n", (long)ra.nread,
               ra.buf);
        return 1;
    }

    /* VEOF (^D) on empty line must produce 0-byte EOF read. */
    const char eof_ch = 0x04;
    if (inject_tty_bytes(&eof_ch, 1u) != 0) {
        printf("[FAIL] TTY_OP_INJECT EOF failed\n");
        return 1;
    }
    char eb[8] = {0};
    if (read(STDIN_FILENO, eb, sizeof(eb)) != 0) {
        printf("[FAIL] VEOF expected 0-byte read\n");
        return 1;
    }
    printf("[OK] canonical line discipline (VERASE, VKILL, ICRNL, VEOF) "
           "verified\n");
    return 0;
}

static int test_raw_mode_and_multi_server_ppoll(int pfd[2],
                                                const struct termios *orig) {
    struct termios raw = *orig;
    raw.c_lflag &= ~(ICANON | ECHO);
    raw.c_cc[VMIN] = 1u;
    raw.c_cc[VTIME] = 0u;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) != 0) {
        printf("[FAIL] tcsetattr(raw) failed errno=%d\n", errno);
        return 1;
    }

    struct pollfd pfds[2] = {
        {.fd = STDIN_FILENO, .events = POLLIN, .revents = 0},
        {.fd = pfd[0], .events = POLLIN, .revents = 0},
    };
    struct timespec short_to = {.tv_sec = 0, .tv_nsec = 20000000L};
    int r0 = ppoll(pfds, 2u, &short_to, NULL);
    if (r0 != 0) {
        printf("[FAIL] multi-server ppoll timeout expected 0, got %d\n", r0);
        return 1;
    }

    /* Raw 1-byte input wakes multi-server ppoll on TTY without newline. */
    const char z = 'Z';
    if (inject_tty_bytes(&z, 1u) != 0) {
        printf("[FAIL] raw inject failed\n");
        return 1;
    }
    struct timespec wait_to = {.tv_sec = 0, .tv_nsec = 100000000L};
    int r1 = ppoll(pfds, 2u, &wait_to, NULL);
    if (r1 != 1 || !(pfds[0].revents & POLLIN) || pfds[1].revents != 0) {
        printf("[FAIL] multi-server ppoll TTY ready mismatch r=%d (%x,%x)\n",
               r1, pfds[0].revents, pfds[1].revents);
        return 1;
    }
    char got = 0;
    if (read(STDIN_FILENO, &got, 1u) != 1 || got != 'Z') {
        printf("[FAIL] raw stdin read got '%c'\n", got);
        return 1;
    }

    /* Pipe write wakes multi-server ppoll on pipe FD while TTY is idle. */
    if (write(pfd[1], "P", 1u) != 1) {
        printf("[FAIL] pipe write failed\n");
        return 1;
    }
    int r2 = ppoll(pfds, 2u, &wait_to, NULL);
    if (r2 != 1 || pfds[0].revents != 0 || !(pfds[1].revents & POLLIN)) {
        printf("[FAIL] multi-server ppoll pipe ready mismatch r=%d (%x,%x)\n",
               r2, pfds[0].revents, pfds[1].revents);
        return 1;
    }
    char pgot = 0;
    if (read(pfd[0], &pgot, 1u) != 1 || pgot != 'P') {
        printf("[FAIL] pipe readback mismatch\n");
        return 1;
    }

    (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
    printf("[OK] raw mode and multi-server ppoll (TTY + pipe) verified\n");
    return 0;
}

static volatile sig_atomic_t g_winch_seen;

static void on_winch(int sig) {
    (void)sig;
    g_winch_seen = 1;
}

static int test_pty_and_ioctl(void) {
    int master = posix_openpt(O_RDWR | O_NOCTTY | O_CLOEXEC);
    if (master < 0 || grantpt(master) != 0 || unlockpt(master) != 0) {
        printf("[FAIL] PTY master open/grant/unlock failed errno=%d\n", errno);
        if (master >= 0) {
            (void)close(master);
        }
        return 1;
    }

    char pts_path[32] = {0};
    if (ptsname_r(master, pts_path, sizeof(pts_path)) != 0 ||
        strncmp(pts_path, "/dev/pts/", 9u) != 0) {
        printf("[FAIL] ptsname_r failed path='%s'\n", pts_path);
        (void)close(master);
        return 1;
    }

    int slave = open(pts_path, O_RDWR | O_CLOEXEC);
    if (slave < 0) {
        printf("[FAIL] open(%s) failed errno=%d\n", pts_path, errno);
        (void)close(master);
        return 1;
    }

    struct stat st = {0};
    char tname[32] = {0};
    if (!isatty(master) || !isatty(slave) || fstat(slave, &st) != 0 ||
        !S_ISCHR(st.st_mode) || ttyname_r(slave, tname, sizeof(tname)) != 0 ||
        strcmp(tname, pts_path) != 0) {
        printf("[FAIL] PTY isatty/fstat/ttyname mismatch\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }

    /* Test ioctl TIOCSCTTY, TIOCSWINSZ/TIOCGWINSZ, and SIGWINCH delivery. */
    g_winch_seen = 0;
    struct sigaction sa = {0};
    sa.sa_handler = on_winch;
    (void)sigaction(SIGWINCH, &sa, NULL);
    if (ioctl(slave, TIOCSCTTY, 0) != 0) {
        printf("[FAIL] ioctl(TIOCSCTTY) failed errno=%d\n", errno);
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    struct winsize ws = {.ws_row = 42u, .ws_col = 132u};
    struct winsize got_ws = {0};
    if (ioctl(master, TIOCSWINSZ, &ws) != 0 ||
        ioctl(slave, TIOCGWINSZ, &got_ws) != 0 || got_ws.ws_row != 42u ||
        got_ws.ws_col != 132u || !g_winch_seen) {
        printf("[FAIL] PTY winsize/SIGWINCH mismatch (%ux%u winch=%d)\n",
               got_ws.ws_row, got_ws.ws_col, (int)g_winch_seen);
        (void)close(slave);
        (void)close(master);
        return 1;
    }

    /* Slave -> master write with ONLCR, FIONREAD, and poll. */
    if (write(slave, "hi\n", 3u) != 3) {
        printf("[FAIL] PTY slave write failed\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    int avail = 0;
    if (ioctl(master, FIONREAD, &avail) != 0 || avail != 4) {
        printf("[FAIL] PTY FIONREAD expected 4, got %d\n", avail);
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    struct pollfd mp = {.fd = master, .events = POLLIN, .revents = 0};
    if (poll(&mp, 1u, 100) != 1 || !(mp.revents & POLLIN)) {
        printf("[FAIL] PTY master poll POLLIN failed\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    char mbuf[16] = {0};
    if (read(master, mbuf, sizeof(mbuf) - 1u) != 4 ||
        strcmp(mbuf, "hi\r\n") != 0) {
        printf("[FAIL] PTY master read got '%s'\n", mbuf);
        (void)close(slave);
        (void)close(master);
        return 1;
    }

    /* Master -> slave canonical input + echo back to master. */
    if (write(master, "ok\r", 3u) != 3) {
        printf("[FAIL] PTY master write failed\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    char sbuf[16] = {0};
    if (read(slave, sbuf, sizeof(sbuf) - 1u) != 3 ||
        strcmp(sbuf, "ok\n") != 0) {
        printf("[FAIL] PTY slave read got '%s'\n", sbuf);
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    /* Drain echo from master. */
    memset(mbuf, 0, sizeof(mbuf));
    if (read(master, mbuf, sizeof(mbuf) - 1u) != 4 ||
        strcmp(mbuf, "ok\r\n") != 0) {
        printf("[FAIL] PTY echo mismatch got '%s'\n", mbuf);
        (void)close(slave);
        (void)close(master);
        return 1;
    }

    /* Fork child on PTY slave: Ctrl-C triggers ISIG SIGINT, exit yields EOF. */
    pid_t pid = fork();
    if (pid < 0) {
        printf("[FAIL] PTY fork failed\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    if (pid == 0) {
        (void)close(master);
        (void)setsid();
        (void)ioctl(slave, TIOCSCTTY, 0);
        (void)write(slave, "R", 1u);
        for (;;) {
            (void)pause();
        }
    }
    (void)close(slave);

    char rdy = 0;
    if (read(master, &rdy, 1u) != 1 || rdy != 'R') {
        printf("[FAIL] PTY child ready byte failed\n");
        (void)kill(pid, SIGKILL);
        (void)waitpid(pid, NULL, 0);
        (void)close(master);
        return 1;
    }
    const char ctrl_c = 0x03;
    (void)write(master, &ctrl_c, 1u);
    int wst = 0;
    if (waitpid(pid, &wst, 0) != pid || !WIFSIGNALED(wst) ||
        WTERMSIG(wst) != SIGINT) {
        printf("[FAIL] PTY ISIG child status=0x%x\n", wst);
        (void)close(master);
        return 1;
    }

    /* Verify ISIG echoed "^C\r\n" even with NOFLSH clear, then master must
     * observe POLLHUP without POLLOUT and 0-byte EOF. */
    char drain[16] = {0};
    if (read_master_expect(master, "^C\r\n", 4u) != 0) {
        printf("[FAIL] PTY ISIG ^C\\r\\n echo missing\n");
        (void)close(master);
        return 1;
    }
    mp.events = POLLIN | POLLOUT;
    mp.revents = 0;
    if (poll(&mp, 1u, 100) != 1 || !(mp.revents & POLLHUP) ||
        (mp.revents & POLLOUT) != 0 ||
        read(master, drain, sizeof(drain)) != 0) {
        printf("[FAIL] PTY master EOF/POLLHUP/!POLLOUT after slave exit "
               "rev=0x%x\n",
               (unsigned)mp.revents);
        (void)close(master);
        return 1;
    }

    (void)close(master);
    printf("[OK] Ring 3 PTY (/dev/ptmx, /dev/pts/N), ioctl, SIGWINCH, ISIG, "
           "and POLLHUP verified\n");
    return 0;
}

static double elapsed_ms_since(const struct timespec *t0) {
    struct timespec t1 = {0};
    (void)clock_gettime(CLOCK_MONOTONIC, &t1);
    return ((double)(t1.tv_sec - t0->tv_sec) * 1000.0) +
           ((double)(t1.tv_nsec - t0->tv_nsec) / 1000000.0);
}

static int open_pty_pair(int *master_out, int *slave_out) {
    int master = posix_openpt(O_RDWR | O_NOCTTY | O_CLOEXEC);
    if (master < 0) {
        return -1;
    }
    if (grantpt(master) != 0 || unlockpt(master) != 0) {
        (void)close(master);
        return -1;
    }
    char pts_path[32] = {0};
    if (ptsname_r(master, pts_path, sizeof(pts_path)) != 0) {
        (void)close(master);
        return -1;
    }
    int slave = open(pts_path, O_RDWR | O_CLOEXEC);
    if (slave < 0) {
        (void)close(master);
        return -1;
    }
    *master_out = master;
    *slave_out = slave;
    return 0;
}

static int read_master_expect(int master, const char *want, size_t n) {
    char buf[64] = {0};
    size_t got = 0u;
    while (got < n) {
        ssize_t r = read(master, buf + got, n - got);
        if (r <= 0) {
            return -1;
        }
        got += (size_t)r;
    }
    return (memcmp(buf, want, n) == 0) ? 0 : -1;
}

static int test_raw_vmin_vtime_timing(const struct termios *orig) {
    struct termios t = *orig;
    t.c_iflag &= ~(unsigned)(INLCR | IGNCR | ICRNL | IXON | IXANY | IXOFF);
    t.c_oflag &= ~(unsigned)(OPOST | ONLCR);
    t.c_lflag &= ~(unsigned)(ICANON | ECHO | ISIG | IEXTEN);
    t.c_cc[VMIN] = 0u;
    t.c_cc[VTIME] = 2u; /* 2 tenths of a second = 200 ms. */
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &t) != 0) {
        printf("[FAIL] tcsetattr(raw timing) failed errno=%d\n", errno);
        return 1;
    }

    /* Case C (VMIN=0, VTIME>0): the read timer returns 0 after ~200 ms. */
    (void)tcflush(STDIN_FILENO, TCIFLUSH);
    char buf[16] = {0};
    struct timespec t0 = {0};
    (void)clock_gettime(CLOCK_MONOTONIC, &t0);
    ssize_t n = read(STDIN_FILENO, buf, sizeof(buf));
    double ms = elapsed_ms_since(&t0);
    if (n != 0 || ms < 150.0 || ms > 2000.0) {
        printf("[FAIL] raw VMIN=0/VTIME=2 timeout n=%ld ms=%.0f\n", (long)n,
               ms);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }

    /* Case C (VMIN=0, VTIME>0): early byte arrival returns promptly before
     * VTIME expires. */
    const char early_c = 'E';
    if (inject_tty_bytes(&early_c, 1u) != 0) {
        printf("[FAIL] Case C early byte inject failed\n");
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    (void)clock_gettime(CLOCK_MONOTONIC, &t0);
    n = read(STDIN_FILENO, buf, sizeof(buf));
    ms = elapsed_ms_since(&t0);
    if (n != 1 || buf[0] != 'E' || ms >= 150.0) {
        printf("[FAIL] Case C early byte n=%ld b=0x%02x ms=%.0f\n", (long)n,
               (unsigned char)buf[0], ms);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }

    /* Case A (VMIN=3, VTIME=2): timer must NOT start until the first byte
     * arrives. Wait 300 ms (> VTIME=200 ms) before injecting bare Esc, then
     * verify it returns 1 byte after the subsequent ~200 ms inter-byte timer.
     */
    t.c_cc[VMIN] = 3u;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &t) != 0) {
        printf("[FAIL] tcsetattr(VMIN=3) failed errno=%d\n", errno);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    (void)tcflush(STDIN_FILENO, TCIFLUSH);
    const char esc = '\x1b';
    reader_arg_t r_case_a = {0};
    pthread_t th_a;
    if (pthread_create(&th_a, NULL, stdin_reader_thread, &r_case_a) != 0) {
        printf("[FAIL] pthread_create case A reader failed\n");
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    (void)sleep_ms(300);
    if (__atomic_load_n(&r_case_a.done, __ATOMIC_ACQUIRE) != 0) {
        printf("[FAIL] case A returned early before 1st byte (n=%ld ms=%.0f)\n",
               (long)r_case_a.nread, r_case_a.ms);
        (void)pthread_join(th_a, NULL);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    if (inject_tty_bytes(&esc, 1u) != 0) {
        printf("[FAIL] Esc inject failed\n");
        (void)pthread_join(th_a, NULL);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    if (pthread_join(th_a, NULL) != 0 || r_case_a.nread != 1 ||
        r_case_a.buf[0] != '\x1b' || r_case_a.ms < 450.0 ||
        r_case_a.ms > 3000.0) {
        printf("[FAIL] bare Esc n=%ld b=0x%02x ms=%.0f\n", (long)r_case_a.nread,
               (unsigned char)r_case_a.buf[0], r_case_a.ms);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }

    /* Case A pre-buffered data (0 < ready_len < VMIN before read()): timer must
     * arm at park time and return the buffered byte after ~200 ms. */
    (void)tcflush(STDIN_FILENO, TCIFLUSH);
    if (inject_tty_bytes(&esc, 1u) != 0) {
        printf("[FAIL] Case A pre-buffered Esc inject failed\n");
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    (void)clock_gettime(CLOCK_MONOTONIC, &t0);
    n = read(STDIN_FILENO, buf, sizeof(buf));
    ms = elapsed_ms_since(&t0);
    if (n != 1 || buf[0] != '\x1b' || ms < 150.0 || ms > 2000.0) {
        printf("[FAIL] Case A pre-buffered Esc n=%ld ms=%.0f\n", (long)n, ms);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }

    /* Case A: an escape sequence arriving together returns all 3 bytes promptly
     * without waiting for the inter-byte timer. */
    (void)tcflush(STDIN_FILENO, TCIFLUSH);
    const char seq[3] = {'\x1b', '[', 'A'};
    if (inject_tty_bytes(seq, sizeof(seq)) != 0) {
        printf("[FAIL] escape sequence inject failed\n");
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    (void)clock_gettime(CLOCK_MONOTONIC, &t0);
    n = read(STDIN_FILENO, buf, sizeof(buf));
    ms = elapsed_ms_since(&t0);
    if (n != 3 || memcmp(buf, seq, sizeof(seq)) != 0 || ms >= 150.0) {
        printf("[FAIL] escape sequence n=%ld ms=%.0f\n", (long)n, ms);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }

    /* Case B (VMIN=2, VTIME=0): reader must remain blocked after 1 byte until
     * the 2nd byte arrives, and raw CR/Ctrl-C pass through literally. */
    t.c_cc[VMIN] = 2u;
    t.c_cc[VTIME] = 0u;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &t) != 0) {
        printf("[FAIL] tcsetattr(VMIN=2) failed errno=%d\n", errno);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    (void)tcflush(STDIN_FILENO, TCIFLUSH);
    const char raw_in[2] = {'\r', '\x03'};
    reader_arg_t r_case_b = {0};
    pthread_t th_b;
    if (pthread_create(&th_b, NULL, stdin_reader_thread, &r_case_b) != 0) {
        printf("[FAIL] pthread_create case B reader failed\n");
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    (void)sleep_ms(40);
    if (inject_tty_bytes(&raw_in[0], 1u) != 0) {
        printf("[FAIL] raw passthrough byte 1 inject failed\n");
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    (void)sleep_ms(100);
    if (__atomic_load_n(&r_case_b.done, __ATOMIC_ACQUIRE) != 0) {
        printf("[FAIL] case B returned after 1 byte with VMIN=2\n");
        (void)pthread_join(th_b, NULL);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    if (inject_tty_bytes(&raw_in[1], 1u) != 0) {
        printf("[FAIL] raw passthrough byte 2 inject failed\n");
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    if (pthread_join(th_b, NULL) != 0 || r_case_b.nread != 2 ||
        memcmp(r_case_b.buf, raw_in, sizeof(raw_in)) != 0) {
        printf("[FAIL] raw CR/Ctrl-C passthrough n=%ld\n",
               (long)r_case_b.nread);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }

    /* Case B min(VMIN, want): a 1-byte read with VMIN=4 returns once 1 byte is
     * available rather than blocking forever. */
    t.c_cc[VMIN] = 4u;
    t.c_cc[VTIME] = 0u;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &t) != 0) {
        printf("[FAIL] tcsetattr(VMIN=4) failed errno=%d\n", errno);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    const char one_q = 'Q';
    if (inject_tty_bytes(&one_q, 1u) != 0) {
        printf("[FAIL] VMIN=4 1-byte inject failed\n");
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    char qgot = 0;
    if (read(STDIN_FILENO, &qgot, 1u) != 1 || qgot != 'Q') {
        printf("[FAIL] min(VMIN, want) 1-byte read failed got=0x%02x\n",
               (unsigned char)qgot);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }

    /* Dynamic transition Case B -> Case D (VMIN=0, VTIME=0) wakes parked reader
     * immediately with 0. */
    reader_arg_t r_b2d = {0};
    pthread_t th_b2d;
    if (pthread_create(&th_b2d, NULL, stdin_reader_thread, &r_b2d) != 0) {
        printf("[FAIL] pthread_create case B->D reader failed\n");
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    (void)sleep_ms(40);
    t.c_cc[VMIN] = 0u;
    t.c_cc[VTIME] = 0u;
    if (tcsetattr(STDIN_FILENO, TCSANOW, &t) != 0) {
        printf("[FAIL] tcsetattr(B->D) failed errno=%d\n", errno);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    if (pthread_join(th_b2d, NULL) != 0 || r_b2d.nread != 0) {
        printf("[FAIL] dynamic B->D wakeup failed n=%ld\n", (long)r_b2d.nread);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }

    /* Case D (VMIN=0, VTIME=0): return 0 immediately with no input. */
    t.c_cc[VMIN] = 0u;
    t.c_cc[VTIME] = 0u;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &t) != 0) {
        printf("[FAIL] tcsetattr(case D) failed errno=%d\n", errno);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    (void)tcflush(STDIN_FILENO, TCIFLUSH);
    (void)clock_gettime(CLOCK_MONOTONIC, &t0);
    n = read(STDIN_FILENO, buf, sizeof(buf));
    ms = elapsed_ms_since(&t0);
    if (n != 0 || ms >= 150.0) {
        printf("[FAIL] case D immediate read n=%ld ms=%.0f\n", (long)n, ms);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    /* Case D with buffered bytes returns them immediately without waiting. */
    const char d_in[2] = {'D', '2'};
    if (inject_tty_bytes(d_in, sizeof(d_in)) != 0) {
        printf("[FAIL] case D buffered inject failed\n");
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    (void)clock_gettime(CLOCK_MONOTONIC, &t0);
    n = read(STDIN_FILENO, buf, sizeof(buf));
    ms = elapsed_ms_since(&t0);
    if (n != 2 || memcmp(buf, d_in, sizeof(d_in)) != 0 || ms >= 150.0) {
        printf("[FAIL] case D buffered read n=%ld ms=%.0f\n", (long)n, ms);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }

    /* Case A timer reset (XBD 11.1.7): bytes arriving in gaps shorter than
     * VTIME keep the inter-byte timer alive, so all VMIN bytes return together
     * instead of a partial read at the first expiry. */
    t.c_cc[VMIN] = 3u;
    t.c_cc[VTIME] = 4u; /* 400 ms inter-byte timer. */
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &t) != 0) {
        printf("[FAIL] tcsetattr(timer reset) failed errno=%d\n", errno);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    (void)tcflush(STDIN_FILENO, TCIFLUSH);
    reader_arg_t ra = {0};
    pthread_t th;
    if (pthread_create(&th, NULL, stdin_reader_thread, &ra) != 0) {
        printf("[FAIL] pthread_create timer-reset reader failed\n");
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    (void)sleep_ms(50);
    (void)inject_tty_bytes(&esc, 1u);
    (void)sleep_ms(250);
    (void)inject_tty_bytes(&seq[1], 1u); /* '[' */
    (void)sleep_ms(250);
    (void)inject_tty_bytes(&seq[2], 1u); /* 'A' */
    if (pthread_join(th, NULL) != 0 || ra.nread != 3 ||
        memcmp(ra.buf, seq, 3u) != 0 || ra.ms < 300.0 || ra.ms > 2500.0) {
        printf("[FAIL] gapped escape n=%ld ms=%.0f buf='%.*s'\n",
               (long)ra.nread, ra.ms, (int)ra.nread, ra.buf);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }

    /* A reader parked before VTIME was enabled must evaluate its deadline after
     * a tcsetattr turns on the read timer (case C timeout). */
    t.c_cc[VMIN] = 1u;
    t.c_cc[VTIME] = 0u;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &t) != 0) {
        printf("[FAIL] tcsetattr(case B park) failed errno=%d\n", errno);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    (void)tcflush(STDIN_FILENO, TCIFLUSH);
    reader_arg_t rb = {0};
    if (pthread_create(&th, NULL, stdin_reader_thread, &rb) != 0) {
        printf("[FAIL] pthread_create setattr reader failed\n");
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    (void)sleep_ms(50);
    t.c_cc[VMIN] = 0u;
    t.c_cc[VTIME] = 2u;
    if (tcsetattr(STDIN_FILENO, TCSANOW, &t) != 0) {
        printf("[FAIL] tcsetattr(enable VTIME) failed errno=%d\n", errno);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    if (pthread_join(th, NULL) != 0 || rb.nread != 0 || rb.ms < 150.0 ||
        rb.ms > 2500.0) {
        printf("[FAIL] parked reader VTIME enable n=%ld ms=%.0f\n",
               (long)rb.nread, rb.ms);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }

    (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
    printf("[OK] raw VMIN/VTIME timing (4 cases, bare Esc, escape sequence) "
           "verified\n");
    return 0;
}

static int test_ixon_console_write_hold(const struct termios *orig) {
    /* A console write parks while IXON output is suspended and flushes with its
     * data intact when Ctrl-Q resumes output. */
    struct termios t = *orig;
    t.c_lflag &= ~(unsigned)(ICANON | ECHO);
    t.c_iflag |= IXON;
    t.c_cc[VMIN] = 1u;
    t.c_cc[VTIME] = 0u;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &t) != 0) {
        printf("[FAIL] tcsetattr(console hold) failed errno=%d\n", errno);
        return 1;
    }
    (void)tcflush(STDIN_FILENO, TCIFLUSH);
    const char ctrl_s = '\x13';
    const char ctrl_q = '\x11';
    if (inject_tty_bytes(&ctrl_s, 1u) != 0) {
        printf("[FAIL] console Ctrl-S inject failed\n");
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    /* Console poll(POLLOUT) must report not-writable while output is stopped.
     */
    struct pollfd cpfd = {.fd = STDOUT_FILENO, .events = POLLOUT, .revents = 0};
    if (poll(&cpfd, 1u, 0) != 0 || cpfd.revents != 0) {
        printf("[FAIL] console poll(POLLOUT) ready while stopped rev=0x%x\n",
               (unsigned)cpfd.revents);
        (void)inject_tty_bytes(&ctrl_q, 1u);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    writer_arg_t wa = {.buf = "XY", .len = 2u, .nwrite = 0, .ms = 0.0};
    pthread_t th;
    if (pthread_create(&th, NULL, stdout_writer_thread, &wa) != 0) {
        printf("[FAIL] pthread_create console writer failed\n");
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    (void)sleep_ms(150);
    if (inject_tty_bytes(&ctrl_q, 1u) != 0) {
        printf("[FAIL] console Ctrl-Q inject failed\n");
        (void)pthread_join(th, NULL);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    int failed = 0;
    if (pthread_join(th, NULL) != 0 || wa.nwrite != 2 || wa.ms < 100.0 ||
        wa.ms > 2500.0) {
        printf("[FAIL] console write hold n=%ld ms=%.0f\n", (long)wa.nwrite,
               wa.ms);
        failed = 1;
    }
    cpfd.revents = 0;
    if (!failed && (poll(&cpfd, 1u, 0) != 1 || (cpfd.revents & POLLOUT) == 0)) {
        printf("[FAIL] console poll(POLLOUT) not ready after Ctrl-Q\n");
        failed = 1;
    }
    (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
    if (failed) {
        return 1;
    }
    printf("[OK] IXON console write hold and release verified\n");
    return 0;
}

static volatile sig_atomic_t g_cbreak_sigint;

static void on_cbreak_sigint(int sig) {
    (void)sig;
    g_cbreak_sigint = 1;
}

static int test_cbreak_isig_icrnl_onlcr(const struct termios *orig) {
    /* Console cbreak: ICANON off with ISIG and ICRNL on maps CR to NL. */
    struct termios t = *orig;
    t.c_lflag &= ~(unsigned)(ICANON | ECHO);
    t.c_iflag |= ICRNL;
    t.c_cc[VMIN] = 1u;
    t.c_cc[VTIME] = 0u;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &t) != 0) {
        printf("[FAIL] tcsetattr(cbreak) failed errno=%d\n", errno);
        return 1;
    }
    (void)tcflush(STDIN_FILENO, TCIFLUSH);
    const char cr = '\r';
    if (inject_tty_bytes(&cr, 1u) != 0) {
        printf("[FAIL] cbreak CR inject failed\n");
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    char b = 0;
    if (read(STDIN_FILENO, &b, 1u) != 1 || b != '\n') {
        printf("[FAIL] cbreak ICRNL expected NL got 0x%02x\n",
               (unsigned char)b);
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
        return 1;
    }
    (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);

    /* PTY slave output with OPOST and ONLCR maps NL to CR-NL. */
    int master = -1;
    int slave = -1;
    if (open_pty_pair(&master, &slave) != 0) {
        printf("[FAIL] PTY open for OPOST/ONLCR failed\n");
        return 1;
    }
    struct termios pt = {0};
    if (tcgetattr(slave, &pt) != 0) {
        printf("[FAIL] PTY tcgetattr for OPOST/ONLCR failed\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    pt.c_lflag &= ~(unsigned)(ICANON | ECHO);
    pt.c_iflag &= ~(unsigned)(ICRNL | IXON | IXOFF);
    pt.c_oflag |= (unsigned)(OPOST | ONLCR);
    pt.c_cc[VMIN] = 1u;
    pt.c_cc[VTIME] = 0u;
    if (tcsetattr(slave, TCSANOW, &pt) != 0 || write(slave, "a\nb", 3u) != 3 ||
        read_master_expect(master, "a\r\nb", 4u) != 0) {
        printf("[FAIL] OPOST/ONLCR slave output mismatch\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    (void)close(slave);
    (void)close(master);

    /* PTY cbreak child: ISIG set turns Ctrl-C into SIGINT. */
    if (open_pty_pair(&master, &slave) != 0) {
        printf("[FAIL] PTY open for cbreak ISIG failed\n");
        return 1;
    }
    pid_t pid = fork();
    if (pid < 0) {
        printf("[FAIL] cbreak fork failed\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    if (pid == 0) {
        (void)close(master);
        (void)setsid();
        (void)ioctl(slave, TIOCSCTTY, 0);
        struct termios ct = {0};
        if (tcgetattr(slave, &ct) != 0) {
            _exit(3);
        }
        ct.c_lflag &= ~(unsigned)(ICANON | ECHO);
        ct.c_lflag |= ISIG;
        ct.c_iflag |= ICRNL;
        ct.c_oflag |= (unsigned)(OPOST | ONLCR);
        ct.c_cc[VMIN] = 1u;
        ct.c_cc[VTIME] = 0u;
        if (tcsetattr(slave, TCSANOW, &ct) != 0) {
            _exit(3);
        }
        struct sigaction sa = {0};
        sa.sa_handler = on_cbreak_sigint;
        (void)sigaction(SIGINT, &sa, NULL);
        g_cbreak_sigint = 0;
        (void)write(slave, "R", 1u);
        for (int i = 0; i < 200 && g_cbreak_sigint == 0; i++) {
            struct timespec d = {.tv_sec = 0, .tv_nsec = 10000000L};
            (void)clock_nanosleep(CLOCK_MONOTONIC, 0, &d, NULL);
        }
        if (g_cbreak_sigint == 0) {
            _exit(2);
        }
        (void)write(slave, "G", 1u);
        _exit(0);
    }
    (void)close(slave);
    int wst = 0;
    int failed = 0;
    char rdy = 0;
    if (read(master, &rdy, 1u) != 1 || rdy != 'R') {
        printf("[FAIL] cbreak child ready byte failed\n");
        failed = 1;
    }
    if (!failed) {
        const char ctrl_c = '\x03';
        if (write(master, &ctrl_c, 1u) != 1) {
            printf("[FAIL] cbreak Ctrl-C write failed\n");
            failed = 1;
        }
    }
    if (!failed && (waitpid(pid, &wst, 0) != pid || !WIFEXITED(wst) ||
                    WEXITSTATUS(wst) != 0)) {
        printf("[FAIL] cbreak ISIG child status=0x%x\n", wst);
        failed = 1;
    }
    if (!failed && read_master_expect(master, "G", 1u) != 0) {
        printf("[FAIL] cbreak child post-signal write mismatch\n");
        failed = 1;
    }
    (void)close(master);
    if (failed) {
        (void)kill(pid, SIGKILL);
        (void)waitpid(pid, NULL, 0);
        return 1;
    }
    printf("[OK] cbreak ISIG SIGINT, ICRNL, and OPOST/ONLCR output verified\n");
    return 0;
}

static int test_ixon_ixany_ixoff_pty(void) {
    int master = -1;
    int slave = -1;
    if (open_pty_pair(&master, &slave) != 0) {
        printf("[FAIL] PTY open for flow control failed\n");
        return 1;
    }
    struct termios t = {0};
    int nb = 1;
    if (tcgetattr(slave, &t) != 0) {
        printf("[FAIL] PTY tcgetattr for flow control failed\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    t.c_iflag = IXON;
    t.c_oflag = 0u;
    t.c_lflag &= ~(unsigned)(ICANON | ECHO);
    t.c_cc[VMIN] = 1u;
    t.c_cc[VTIME] = 0u;
    if (tcsetattr(slave, TCSANOW, &t) != 0 || ioctl(slave, FIONBIO, &nb) != 0) {
        printf("[FAIL] PTY flow control setup failed errno=%d\n", errno);
        (void)close(slave);
        (void)close(master);
        return 1;
    }

    /* Ctrl-S suspends slave output; Ctrl-Q releases it. Neither control byte
     * reaches the slave reader. */
    const char ctrl_s = '\x13';
    const char ctrl_q = '\x11';
    int failed = 0;
    if (write(master, &ctrl_s, 1u) != 1) {
        printf("[FAIL] Ctrl-S write failed\n");
        failed = 1;
    }
    struct pollfd spfd = {.fd = slave, .events = POLLOUT, .revents = 0};
    if (!failed && (poll(&spfd, 1u, 0) != 0 || spfd.revents != 0)) {
        printf("[FAIL] PTY poll(POLLOUT) ready while Ctrl-S stopped\n");
        failed = 1;
    }
    errno = 0;
    if (!failed && (write(slave, "ABC", 3u) != -1 || errno != EAGAIN)) {
        printf("[FAIL] Ctrl-S did not suspend slave output (errno=%d)\n",
               errno);
        failed = 1;
    }
    if (!failed && write(master, &ctrl_q, 1u) != 1) {
        printf("[FAIL] Ctrl-Q write failed\n");
        failed = 1;
    }
    spfd.revents = 0;
    if (!failed && (poll(&spfd, 1u, 0) != 1 || (spfd.revents & POLLOUT) == 0)) {
        printf("[FAIL] PTY poll(POLLOUT) not ready after Ctrl-Q\n");
        failed = 1;
    }
    if (!failed && (write(slave, "ABC", 3u) != 3 ||
                    read_master_expect(master, "ABC", 3u) != 0)) {
        printf("[FAIL] Ctrl-Q did not release slave output\n");
        failed = 1;
    }
    errno = 0;
    char pb = 0;
    if (!failed && (read(slave, &pb, 1u) != -1 || errno != EAGAIN)) {
        printf("[FAIL] flow control byte leaked to slave reader\n");
        failed = 1;
    }

    /* IXANY: any input character restarts output and continues as input. */
    if (!failed && tcgetattr(slave, &t) != 0) {
        printf("[FAIL] IXANY tcgetattr failed\n");
        failed = 1;
    }
    if (!failed) {
        t.c_iflag |= IXANY;
        if (tcsetattr(slave, TCSANOW, &t) != 0 ||
            write(master, &ctrl_s, 1u) != 1) {
            printf("[FAIL] IXANY setup failed\n");
            failed = 1;
        }
    }
    errno = 0;
    if (!failed && (write(slave, "D", 1u) != -1 || errno != EAGAIN)) {
        printf("[FAIL] IXANY Ctrl-S did not suspend output\n");
        failed = 1;
    }
    if (!failed) {
        const char x = 'x';
        if (write(master, &x, 1u) != 1 || write(slave, "D", 1u) != 1 ||
            read_master_expect(master, "D", 1u) != 0) {
            printf("[FAIL] IXANY restart failed\n");
            failed = 1;
        }
    }
    errno = 0;
    if (!failed && (read(slave, &pb, 1u) != 1 || pb != 'x')) {
        printf("[FAIL] IXANY restart char not delivered to slave reader\n");
        failed = 1;
    }

    /* IXOFF: the server sends VSTOP above the input high water mark and VSTART
     * once the queue drains to the low water mark. */
    if (!failed && tcgetattr(slave, &t) != 0) {
        printf("[FAIL] IXOFF tcgetattr failed\n");
        failed = 1;
    }
    if (!failed) {
        t.c_iflag = IXOFF;
        if (tcsetattr(slave, TCSANOW, &t) != 0) {
            printf("[FAIL] IXOFF setup failed\n");
            failed = 1;
        }
    }
    if (!failed) {
        char blob[1200];
        memset(blob, 'A', sizeof(blob));
        if (write(master, blob, sizeof(blob)) != (ssize_t)sizeof(blob)) {
            printf("[FAIL] IXOFF fill write failed\n");
            failed = 1;
        }
    }
    char fc = 0;
    if (!failed && (read(master, &fc, 1u) != 1 || fc != '\x13')) {
        printf("[FAIL] IXOFF VSTOP missing (got 0x%02x)\n", (unsigned char)fc);
        failed = 1;
    }
    if (!failed) {
        char db[512];
        for (;;) {
            ssize_t r = read(slave, db, sizeof(db));
            if (r < 0 && errno == EAGAIN) {
                break;
            }
            if (r <= 0) {
                printf("[FAIL] IXOFF drain read r=%ld errno=%d\n", (long)r,
                       errno);
                failed = 1;
                break;
            }
        }
    }
    if (!failed && (read(master, &fc, 1u) != 1 || fc != '\x11')) {
        printf("[FAIL] IXOFF VSTART missing (got 0x%02x)\n", (unsigned char)fc);
        failed = 1;
    }
    /* Disabling IXOFF while input is stopped must emit VSTART so the peer is
     * not left frozen. */
    if (!failed) {
        char blob2[1100];
        memset(blob2, 'B', sizeof(blob2));
        if (write(master, blob2, sizeof(blob2)) != (ssize_t)sizeof(blob2) ||
            read(master, &fc, 1u) != 1 || fc != '\x13') {
            printf("[FAIL] IXOFF 2nd VSTOP missing\n");
            failed = 1;
        }
    }
    if (!failed) {
        t.c_iflag = 0u;
        if (tcsetattr(slave, TCSANOW, &t) != 0 || read(master, &fc, 1u) != 1 ||
            fc != '\x11') {
            printf("[FAIL] disabling IXOFF did not emit VSTART\n");
            failed = 1;
        }
    }
    /* tcflow(TCIOFF/TCION) must transmit VSTOP/VSTART to the master. */
    if (!failed && (tcflow(slave, TCIOFF) != 0 ||
                    read_master_expect(master, "\x13", 1u) != 0 ||
                    tcflow(slave, TCION) != 0 ||
                    read_master_expect(master, "\x11", 1u) != 0)) {
        printf("[FAIL] tcflow(TCIOFF/TCION) VSTOP/VSTART transmit failed\n");
        failed = 1;
    }

    (void)close(slave);
    (void)close(master);
    if (failed) {
        return 1;
    }
    printf("[OK] IXON, IXANY, and IXOFF flow control verified\n");
    return 0;
}

static int test_oxtabs_tabs_pty(void) {
    int master = -1;
    int slave = -1;
    if (open_pty_pair(&master, &slave) != 0) {
        printf("[FAIL] PTY open for OXTABS failed\n");
        return 1;
    }
    struct termios t = {0};
    if (tcgetattr(slave, &t) != 0) {
        printf("[FAIL] PTY tcgetattr for OXTABS failed\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    t.c_iflag &= ~(unsigned)(ICRNL | INLCR | IGNCR | IXON | IXOFF);
    t.c_lflag &= ~(unsigned)(ICANON | ECHO);
    t.c_oflag = (t.c_oflag & ~(unsigned)TABDLY) | (unsigned)(OPOST | TAB3);
    t.c_oflag &= ~(unsigned)(ONLCR | ONLRET);
    t.c_cc[VMIN] = 1u;
    t.c_cc[VTIME] = 0u;
    if (tcsetattr(slave, TCSANOW, &t) != 0) {
        printf("[FAIL] OXTABS setup failed errno=%d\n", errno);
        (void)close(slave);
        (void)close(master);
        return 1;
    }

    int failed = 0;
    if (write(slave, "\tab", 3u) != 3 ||
        read_master_expect(master, "        ab", 10u) != 0) {
        printf("[FAIL] OXTABS tab at column 0 mismatch\n");
        failed = 1;
    }
    /* The column persists across writes: step 1 ended at column 10, so 'x' goes
     * to 11, '\t' expands to 5 spaces (col 16), 'y' goes to 17, and bare '\n'
     * with ONLCR and ONLRET clear leaves the column at 17 (XBD 11.2.3). */
    if (!failed && (write(slave, "x\ty\n", 4u) != 4 ||
                    read_master_expect(master, "x     y\n", 8u) != 0)) {
        printf("[FAIL] OXTABS tab mid-line mismatch\n");
        failed = 1;
    }
    /* With ONLCR and ONLRET clear, '\t' after bare '\n' (col 17) expands to 7
     * spaces to reach column 24. */
    if (!failed && (write(slave, "\t", 1u) != 1 ||
                    read_master_expect(master, "       ", 7u) != 0)) {
        printf("[FAIL] OXTABS bare NL column preservation mismatch\n");
        failed = 1;
    }
    /* With ONLRET set, '\n' resets the column to 0 so '\t' expands to 8 spaces.
     */
    if (!failed) {
        t.c_oflag |= ONLRET;
        if (tcsetattr(slave, TCSANOW, &t) != 0 ||
            write(slave, "A\n\t", 3u) != 3 ||
            read_master_expect(master, "A\n        ", 10u) != 0) {
            printf("[FAIL] OXTABS ONLRET NL column reset mismatch\n");
            failed = 1;
        }
        t.c_oflag &= ~(unsigned)ONLRET;
        if (!failed && tcsetattr(slave, TCSANOW, &t) != 0) {
            failed = 1;
        }
    }
    if (!failed && (write(slave, "abc\rX\t", 6u) != 6 ||
                    read_master_expect(master, "abc\rX       ", 12u) != 0)) {
        printf("[FAIL] OXTABS CR column reset mismatch\n");
        failed = 1;
    }
    if (!failed && (write(slave, "ab\b\t", 4u) != 4 ||
                    read_master_expect(master, "ab\b       ", 10u) != 0)) {
        printf("[FAIL] OXTABS backspace column decrement mismatch\n");
        failed = 1;
    }
    /* Non-printable control bytes (BEL, ESC) must not advance out_col. */
    if (!failed && (write(slave,
                          "\r\x07\x1b"
                          "A\t",
                          5u) != 5 ||
                    read_master_expect(master,
                                       "\r\x07\x1b"
                                       "A       ",
                                       11u) != 0)) {
        printf("[FAIL] OXTABS control-byte column tracking mismatch\n");
        failed = 1;
    }
    /* OXTABS set without OPOST must pass tabs through unchanged. */
    if (!failed) {
        t.c_oflag = OXTABS;
        if (tcsetattr(slave, TCSANOW, &t) != 0 ||
            write(slave, "\tZ", 2u) != 2 ||
            read_master_expect(master, "\tZ", 2u) != 0) {
            printf("[FAIL] raw tab changed with OPOST clear and OXTABS set\n");
            failed = 1;
        }
    }

    (void)close(slave);
    (void)close(master);
    if (failed) {
        return 1;
    }
    printf("[OK] OXTABS/TAB3 expansion and OPOST column tracking verified\n");
    return 0;
}

static volatile sig_atomic_t g_eintr_usr1;
static volatile sig_atomic_t g_vsusp_tstp;
static volatile sig_atomic_t g_vquit_quit;

static void on_eintr_usr1(int sig) {
    (void)sig;
    g_eintr_usr1 = 1;
}

static void on_vsusp_tstp(int sig) {
    (void)sig;
    g_vsusp_tstp = 1;
}

static void on_vquit_quit(int sig) {
    (void)sig;
    g_vquit_quit = 1;
}

static int wait_fionread(int fd, int want_bytes) {
    for (int i = 0; i < 200; i++) {
        int avail = 0;
        if (ioctl(fd, FIONREAD, &avail) == 0 && avail >= want_bytes) {
            return 0;
        }
        (void)sleep_ms(10);
    }
    return -1;
}

static int test_raw_hangup_eintr_nonblock_isig_cfmakeraw(void) {
    /* 1. Verify _POSIX_VDISABLE and cfmakeraw() raw termios bits. */
    struct termios rt = {0};
    rt.c_iflag = IGNBRK | BRKINT | ICRNL | IXON;
    rt.c_oflag = OPOST | ONLCR;
    rt.c_lflag = ECHO | ECHONL | ICANON | ISIG | IEXTEN;
    rt.c_cflag = CS7 | PARENB;
    rt.c_cc[VMIN] = 5u;
    rt.c_cc[VTIME] = 3u;
    cfmakeraw(&rt);
    if (_POSIX_VDISABLE != 0 ||
        (rt.c_iflag & (IGNBRK | BRKINT | ICRNL | IXON)) != 0u ||
        (rt.c_oflag & OPOST) != 0u ||
        (rt.c_lflag & (ECHO | ECHONL | ICANON | ISIG | IEXTEN)) != 0u ||
        (rt.c_cflag & CSIZE) != CS8 || (rt.c_cflag & PARENB) != 0u ||
        rt.c_cc[VMIN] != 1u || rt.c_cc[VTIME] != 0u) {
        printf("[FAIL] cfmakeraw/_POSIX_VDISABLE mismatch\n");
        return 1;
    }

    int master = -1;
    int slave = -1;
    if (open_pty_pair(&master, &slave) != 0) {
        printf("[FAIL] PTY open for raw hardening test failed\n");
        return 1;
    }
    if (tcgetattr(slave, &rt) != 0) {
        printf("[FAIL] PTY tcgetattr failed\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    cfmakeraw(&rt);
    if (tcsetattr(slave, TCSANOW, &rt) != 0) {
        printf("[FAIL] PTY tcsetattr(cfmakeraw) failed\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }

    /* 2. Atomic multi-byte escape sequence delivery to a parked raw reader. */
    fd_reader_arg_t atom = {.fd = slave, .want = 16u};
    pthread_t th;
    if (pthread_create(&th, NULL, fd_reader_thread, &atom) != 0) {
        printf("[FAIL] pthread_create atomic reader failed\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    (void)sleep_ms(40);
    if (write(master, "\x1b[A", 3u) != 3 || pthread_join(th, NULL) != 0 ||
        atom.nread != 3 || memcmp(atom.buf, "\x1b[A", 3u) != 0) {
        printf("[FAIL] atomic escape sequence delivery n=%ld\n",
               (long)atom.nread);
        (void)close(slave);
        (void)close(master);
        return 1;
    }

    /* 3. O_NONBLOCK non-canonical read returns available bytes < VMIN, and
     * Case A poll(POLLIN) wakes on the first byte. */
    rt.c_cc[VMIN] = 5u;
    rt.c_cc[VTIME] = 2u;
    int nb = 1;
    if (tcsetattr(slave, TCSAFLUSH, &rt) != 0 ||
        ioctl(slave, FIONBIO, &nb) != 0) {
        printf("[FAIL] O_NONBLOCK raw setup failed\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    if (write(master, "AB", 2u) != 2) {
        printf("[FAIL] O_NONBLOCK master write failed\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    struct pollfd apfd = {.fd = slave, .events = POLLIN, .revents = 0};
    if (poll(&apfd, 1u, 0) != 1 || (apfd.revents & POLLIN) == 0) {
        printf("[FAIL] Case A poll(POLLIN) missed 1st byte rev=0x%x\n",
               (unsigned)apfd.revents);
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    char nb_buf[8] = {0};
    ssize_t nbr = read(slave, nb_buf, sizeof(nb_buf));
    if (nbr != 2 || memcmp(nb_buf, "AB", 2u) != 0) {
        printf("[FAIL] O_NONBLOCK raw read(<VMIN) got n=%ld errno=%d\n",
               (long)nbr, errno);
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    errno = 0;
    if (read(slave, nb_buf, sizeof(nb_buf)) != -1 || errno != EAGAIN) {
        printf("[FAIL] O_NONBLOCK empty raw read expected EAGAIN\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }

    /* 4. TCOFLUSH discards parked slave writes without transmitting bytes and
     * preserves TCOOFF suspension until TCOON. */
    nb = 0;
    if (ioctl(slave, FIONBIO, &nb) != 0 || tcflow(slave, TCOOFF) != 0) {
        printf("[FAIL] TCOOFF setup failed\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    fd_writer_arg_t w_drop = {.fd = slave, .buf = "DROPPED", .len = 7u};
    if (pthread_create(&th, NULL, fd_writer_thread, &w_drop) != 0) {
        printf("[FAIL] pthread_create TCOFLUSH writer failed\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    (void)sleep_ms(50);
    if (tcflush(slave, TCOFLUSH) != 0 || pthread_join(th, NULL) != 0 ||
        w_drop.nwrite != 7) {
        printf("[FAIL] TCOFLUSH parked writer n=%ld err=%d\n",
               (long)w_drop.nwrite, w_drop.err);
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    struct pollfd mpfd = {.fd = master, .events = POLLIN, .revents = 0};
    struct pollfd spfd = {.fd = slave, .events = POLLOUT, .revents = 0};
    if (poll(&mpfd, 1u, 0) != 0 || poll(&spfd, 1u, 0) != 0) {
        printf("[FAIL] TCOFLUSH leaked bytes or cleared TCOOFF\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    if (tcflow(slave, TCOON) != 0 || poll(&spfd, 1u, 0) != 1 ||
        (spfd.revents & POLLOUT) == 0) {
        printf("[FAIL] TCOON did not restore POLLOUT\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }

    /* 5. EINTR on a parked raw reader must not steal the next keystroke. */
    rt.c_cc[VMIN] = 1u;
    rt.c_cc[VTIME] = 0u;
    if (tcsetattr(slave, TCSAFLUSH, &rt) != 0) {
        printf("[FAIL] EINTR test tcsetattr failed\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    struct sigaction sa = {0};
    sa.sa_handler = on_eintr_usr1;
    struct sigaction old_sa = {0};
    (void)sigaction(SIGUSR1, &sa, &old_sa);
    g_eintr_usr1 = 0;
    fd_reader_arg_t eintr_ra = {.fd = slave, .want = 1u};
    if (pthread_create(&th, NULL, fd_reader_thread, &eintr_ra) != 0) {
        printf("[FAIL] pthread_create EINTR reader failed\n");
        (void)sigaction(SIGUSR1, &old_sa, NULL);
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    (void)sleep_ms(50);
    (void)pthread_kill(th, SIGUSR1);
    if (pthread_join(th, NULL) != 0 || eintr_ra.nread != -1 ||
        eintr_ra.err != EINTR || g_eintr_usr1 == 0) {
        printf("[FAIL] EINTR parked reader n=%ld err=%d sig=%d\n",
               (long)eintr_ra.nread, eintr_ra.err, (int)g_eintr_usr1);
        (void)sigaction(SIGUSR1, &old_sa, NULL);
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    (void)sigaction(SIGUSR1, &old_sa, NULL);
    const char kz = 'Z';
    char kbuf = 0;
    if (write(master, &kz, 1u) != 1 || read(slave, &kbuf, 1u) != 1 ||
        kbuf != 'Z') {
        printf("[FAIL] keystroke lost after EINTR got=0x%02x\n",
               (unsigned char)kbuf);
        (void)close(slave);
        (void)close(master);
        return 1;
    }

    /* 6. PTY master write backpressure (no silent drops past READY_CAP) and
     * EINTR safety on a parked master writer. */
    nb = 1;
    if (ioctl(master, FIONBIO, &nb) != 0) {
        printf("[FAIL] master FIONBIO failed\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    char big[256];
    memset(big, 'M', sizeof(big));
    size_t total_fed = 0u;
    int hit_eagain = 0;
    for (int k = 0; k < 16; k++) {
        errno = 0;
        ssize_t wr = write(master, big, sizeof(big));
        if (wr > 0) {
            total_fed += (size_t)wr;
        } else if (wr == -1 && errno == EAGAIN) {
            hit_eagain = 1;
            break;
        } else {
            printf("[FAIL] master backpressure write wr=%ld errno=%d\n",
                   (long)wr, errno);
            (void)close(slave);
            (void)close(master);
            return 1;
        }
    }
    if (!hit_eagain || total_fed != 2048u) {
        printf("[FAIL] master backpressure fed=%zu eagain=%d\n", total_fed,
               hit_eagain);
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    /* Park a blocking master writer while ready is full, interrupt it with
     * SIGUSR1 (EINTR), then drain slave and verify no ghost bytes leaked. */
    nb = 0;
    if (ioctl(master, FIONBIO, &nb) != 0) {
        printf("[FAIL] master blocking restore failed\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    (void)sigaction(SIGUSR1, &sa, &old_sa);
    g_eintr_usr1 = 0;
    fd_writer_arg_t m_eintr = {.fd = master, .buf = "GHOST", .len = 5u};
    if (pthread_create(&th, NULL, fd_writer_thread, &m_eintr) != 0) {
        printf("[FAIL] pthread_create master EINTR writer failed\n");
        (void)sigaction(SIGUSR1, &old_sa, NULL);
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    (void)sleep_ms(50);
    (void)pthread_kill(th, SIGUSR1);
    if (pthread_join(th, NULL) != 0 || m_eintr.nwrite != -1 ||
        m_eintr.err != EINTR) {
        printf("[FAIL] master EINTR writer n=%ld err=%d\n",
               (long)m_eintr.nwrite, m_eintr.err);
        (void)sigaction(SIGUSR1, &old_sa, NULL);
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    (void)sigaction(SIGUSR1, &old_sa, NULL);
    size_t total_got = 0u;
    while (total_got < total_fed) {
        ssize_t rd = read(slave, big, sizeof(big));
        if (rd <= 0) {
            printf("[FAIL] slave backpressure drain rd=%ld\n", (long)rd);
            (void)close(slave);
            (void)close(master);
            return 1;
        }
        total_got += (size_t)rd;
    }
    struct pollfd ghost_pfd = {.fd = slave, .events = POLLIN, .revents = 0};
    if (poll(&ghost_pfd, 1u, 0) != 0) {
        printf("[FAIL] EINTR master writer leaked ghost bytes to slave\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }

    /* 6b. tcsetattr(TCSANOW) clearing ICANON must commit buffered edit bytes
     * rather than stranding them. */
    struct termios canon_t = rt;
    canon_t.c_lflag |= ICANON;
    if (tcsetattr(slave, TCSAFLUSH, &canon_t) != 0 ||
        write(master, "hi", 2u) != 2 || tcsetattr(slave, TCSANOW, &rt) != 0) {
        printf("[FAIL] ICANON->raw transition setup failed\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    char hbuf[4] = {0};
    if (read(slave, hbuf, sizeof(hbuf)) != 2 || memcmp(hbuf, "hi", 2u) != 0) {
        printf("[FAIL] ICANON->raw stranded edit bytes\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }

    /* 6c. Runtime _POSIX_VDISABLE (XBD 11.1.9): setting VSTOP and VINTR to
     * _POSIX_VDISABLE with IXON|ISIG enabled must let NUL pass through without
     * stopping output or raising SIGINT. */
    struct termios vdis_t = rt;
    vdis_t.c_iflag |= IXON;
    vdis_t.c_lflag |= ISIG;
    vdis_t.c_cc[VSTOP] = (cc_t)_POSIX_VDISABLE;
    vdis_t.c_cc[VINTR] = (cc_t)_POSIX_VDISABLE;
    const char nul_ch = '\0';
    char nul_got = 1;
    struct pollfd vdis_pfd = {.fd = slave, .events = POLLOUT, .revents = 0};
    if (tcsetattr(slave, TCSAFLUSH, &vdis_t) != 0 ||
        write(master, &nul_ch, 1u) != 1 || poll(&vdis_pfd, 1u, 0) != 1 ||
        (vdis_pfd.revents & POLLOUT) == 0 || read(slave, &nul_got, 1u) != 1 ||
        nul_got != '\0') {
        printf("[FAIL] _POSIX_VDISABLE NUL passthrough failed got=0x%02x\n",
               (unsigned char)nul_got);
        (void)close(slave);
        (void)close(master);
        return 1;
    }

    /* 7. PTY master hangup wakes a parked non-canonical (VMIN=4) reader. */
    rt.c_cc[VMIN] = 4u;
    rt.c_cc[VTIME] = 0u;
    if (tcsetattr(slave, TCSAFLUSH, &rt) != 0) {
        printf("[FAIL] hangup test tcsetattr failed\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    fd_reader_arg_t hup_ra = {.fd = slave, .want = 16u};
    if (pthread_create(&th, NULL, fd_reader_thread, &hup_ra) != 0) {
        printf("[FAIL] pthread_create hangup reader failed\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    (void)sleep_ms(50);
    (void)close(master);
    if (pthread_join(th, NULL) != 0 || hup_ra.nread != 0) {
        printf("[FAIL] raw PTY master hangup reader n=%ld err=%d\n",
               (long)hup_ra.nread, hup_ra.err);
        (void)close(slave);
        return 1;
    }
    (void)close(slave);

    /* 8. ISIG VSUSP (Ctrl-Z -> SIGTSTP) with NOFLSH=0 flush of buffered I/O,
     * followed by VQUIT (Ctrl-\ -> SIGQUIT) with NOFLSH=1 preserving output. */
    if (open_pty_pair(&master, &slave) != 0) {
        printf("[FAIL] PTY open for VSUSP/VQUIT failed\n");
        return 1;
    }
    pid_t pid = fork();
    if (pid < 0) {
        printf("[FAIL] VSUSP/VQUIT fork failed\n");
        (void)close(slave);
        (void)close(master);
        return 1;
    }
    if (pid == 0) {
        (void)close(master);
        (void)setsid();
        (void)ioctl(slave, TIOCSCTTY, 0);
        struct termios ct = {0};
        if (tcgetattr(slave, &ct) != 0) {
            _exit(3);
        }
        ct.c_lflag &= ~(unsigned)(ICANON | ECHO | NOFLSH);
        ct.c_lflag |= ISIG;
        ct.c_cc[VMIN] = 1u;
        ct.c_cc[VTIME] = 0u;
        if (tcsetattr(slave, TCSANOW, &ct) != 0) {
            _exit(3);
        }
        struct sigaction tsa = {0};
        tsa.sa_handler = on_vsusp_tstp;
        (void)sigaction(SIGTSTP, &tsa, NULL);
        struct sigaction qsa = {0};
        qsa.sa_handler = on_vquit_quit;
        (void)sigaction(SIGQUIT, &qsa, NULL);
        g_vsusp_tstp = 0;
        g_vquit_quit = 0;
        /* Signal ready ('R'), wait for master to buffer stale input, write
         * stale output ('STALE'), then await VSUSP flush + SIGTSTP. */
        (void)write(slave, "R", 1u);
        char go = 0;
        if (read(slave, &go, 1u) != 1 || go != '1') {
            _exit(4);
        }
        (void)write(slave, "STALE", 5u);
        for (int i = 0; i < 200 && g_vsusp_tstp == 0; i++) {
            (void)sleep_ms(10);
        }
        if (g_vsusp_tstp == 0) {
            _exit(2);
        }
        /* Verify NOFLSH=0 flushed buffered input on slave. */
        int cnb = 1;
        (void)ioctl(slave, FIONBIO, &cnb);
        char rem = 0;
        errno = 0;
        if (read(slave, &rem, 1u) != -1 || errno != EAGAIN) {
            _exit(5);
        }
        /* Now enable NOFLSH, signal phase 2 ('K'), buffer "KEEP", and await
         * VQUIT (SIGQUIT) without flushing "KEEP". */
        ct.c_lflag |= NOFLSH;
        if (tcsetattr(slave, TCSANOW, &ct) != 0) {
            _exit(6);
        }
        (void)write(slave, "K", 1u);
        (void)write(slave, "KEEP", 4u);
        for (int i = 0; i < 200 && g_vquit_quit == 0; i++) {
            (void)sleep_ms(10);
        }
        _exit(g_vquit_quit != 0 ? 0 : 7);
    }
    (void)close(slave);
    char rdy = 0;
    int wst = 0;
    int failed = 0;
    if (read(master, &rdy, 1u) != 1 || rdy != 'R') {
        printf("[FAIL] VSUSP child ready byte failed\n");
        failed = 1;
    }
    if (!failed) {
        /* Release child to write "STALE", wait deterministically via FIONREAD
         * until all 5 bytes are in mbuf, then send stale input + Ctrl-Z (VSUSP)
         * which must flush both "STALE" and "XX". */
        if (write(master, "1", 1u) != 1 || wait_fionread(master, 5) != 0) {
            printf("[FAIL] VSUSP child STALE buffer wait failed\n");
            failed = 1;
        }
        const char flush_seq[3] = {'X', 'X', '\x1a'};
        if (!failed && write(master, flush_seq, 3u) != 3) {
            printf("[FAIL] VSUSP Ctrl-Z write failed\n");
            failed = 1;
        }
    }
    /* Next byte from child must be 'K' (not "STALE", which NOFLSH=0 flushed).
     * Wait deterministically via FIONREAD until all 4 bytes of "KEEP" are in
     * mbuf, send Ctrl-\ (VQUIT) with NOFLSH=1, and verify both SIGQUIT delivery
     * and that "KEEP" survived in mbuf. */
    char k2 = 0;
    if (!failed && (read(master, &k2, 1u) != 1 || k2 != 'K')) {
        printf("[FAIL] NOFLSH=0 did not flush STALE got=0x%02x\n",
               (unsigned char)k2);
        failed = 1;
    }
    if (!failed) {
        if (wait_fionread(master, 4) != 0) {
            printf("[FAIL] NOFLSH=1 KEEP buffer wait failed\n");
            failed = 1;
        }
    }
    if (!failed) {
        const char ctrl_bs = '\x1c';
        if (write(master, &ctrl_bs, 1u) != 1) {
            printf("[FAIL] VQUIT Ctrl-\\ write failed\n");
            failed = 1;
        }
    }
    if (!failed && (waitpid(pid, &wst, 0) != pid || !WIFEXITED(wst) ||
                    WEXITSTATUS(wst) != 0)) {
        printf("[FAIL] VSUSP/VQUIT child status=0x%x\n", wst);
        failed = 1;
    }
    if (!failed && read_master_expect(master, "KEEP", 4u) != 0) {
        printf("[FAIL] NOFLSH=1 flushed buffered KEEP output\n");
        failed = 1;
    }
    (void)close(master);
    if (failed) {
        (void)kill(pid, SIGKILL);
        (void)waitpid(pid, NULL, 0);
        return 1;
    }

    printf("[OK] raw hangup, EINTR safety, O_NONBLOCK, TCOFLUSH, VSUSP, and "
           "cfmakeraw verified\n");
    return 0;
}

int main(void) {
    int pfd[2] = {-1, -1};
    if (pipe2(pfd, O_CLOEXEC) != 0) {
        printf("[FAIL] ttytest pipe2 failed errno=%d\n", errno);
        return 1;
    }
    struct termios orig = {0};
    int rc = test_isatty_and_termios_basics(pfd[0], &orig);
    if (rc == 0) {
        rc = test_canonical_line_editing_and_blocking_read();
    }
    if (rc == 0) {
        rc = test_raw_mode_and_multi_server_ppoll(pfd, &orig);
    }
    if (rc == 0) {
        rc = test_pty_and_ioctl();
    }
    if (rc == 0) {
        rc = test_raw_vmin_vtime_timing(&orig);
    }
    if (rc == 0) {
        rc = test_ixon_console_write_hold(&orig);
    }
    if (rc == 0) {
        rc = test_cbreak_isig_icrnl_onlcr(&orig);
    }
    if (rc == 0) {
        rc = test_ixon_ixany_ixoff_pty();
    }
    if (rc == 0) {
        rc = test_oxtabs_tabs_pty();
    }
    if (rc == 0) {
        rc = test_raw_hangup_eintr_nonblock_isig_cfmakeraw();
    }
    close(pfd[0]);
    close(pfd[1]);
    return rc;
}
