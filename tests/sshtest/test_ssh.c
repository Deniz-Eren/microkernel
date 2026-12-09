/**
 * @file     test_ssh.c
 * @brief    Ring 3 OpenSSH ssh-keygen end-to-end bootfs test
 *
 * @details  The test drives the dynamic `/boot/ssh-keygen` OpenSSH Portable
 * binary through fork and execv, verifies Ed25519 and RSA key generation into
 * `/tmp`, and checks the public key encoding and the fingerprint decoding of
 * the generated keys ({need}`COMP_IPC_0021`, {need}`ADR_0059`).
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: VER_IPC_0014 */

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define KEY_DIR "/tmp/sshtest"

/* Run ssh-keygen and capture stdout into out (if non-NULL). */
static int run_keygen_capture(char *const argv[], char *out, size_t out_cap) {
    if (out != NULL && out_cap == 0u) {
        return -1;
    }
    int pfd[2] = {-1, -1};
    if (out != NULL && pipe2(pfd, O_CLOEXEC) != 0) {
        printf("[FAIL] sshtest: pipe2 failed (errno=%d)\n", errno);
        return -1;
    }
    pid_t pid = fork();
    if (pid < 0) {
        if (out != NULL) {
            (void)close(pfd[0]);
            (void)close(pfd[1]);
        }
        printf("[FAIL] sshtest: fork failed (errno=%d)\n", errno);
        return -1;
    }
    if (pid == 0) {
        if (out != NULL) {
            (void)dup2(pfd[1], STDOUT_FILENO);
            (void)close(pfd[0]);
            (void)close(pfd[1]);
        }
        (void)execv(argv[0], argv);
        _exit(127);
    }
    if (out != NULL) {
        (void)close(pfd[1]);
        size_t got = 0u;
        while (got + 1u < out_cap) {
            ssize_t n = read(pfd[0], out + got, out_cap - 1u - got);
            if (n < 0) {
                if (errno == EINTR) {
                    continue;
                }
                break;
            }
            if (n == 0) {
                break;
            }
            got += (size_t)n;
        }
        out[got] = '\0';
        (void)close(pfd[0]);
    }
    int status = 0;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) {
            printf("[FAIL] sshtest: waitpid failed (errno=%d)\n", errno);
            return -1;
        }
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        if (WIFSIGNALED(status)) {
            printf("[FAIL] sshtest: ssh-keygen killed by signal %d\n",
                   WTERMSIG(status));
        } else {
            printf("[FAIL] sshtest: ssh-keygen exited %d\n",
                   WEXITSTATUS(status));
        }
        return -1;
    }
    return 0;
}

static int run_keygen(char *const argv[]) {
    return run_keygen_capture(argv, NULL, 0u);
}

/* Read one small file into a NUL-terminated buffer; returns the length or -1.
 */
static long read_small(const char *path, char *buf, size_t cap) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        return -1;
    }
    size_t got = 0u;
    while (got + 1u < cap) {
        long n = (long)read(fd, buf + got, cap - 1u - got);
        if (n < 0) {
            (void)close(fd);
            return -1;
        }
        if (n == 0) {
            break;
        }
        got += (size_t)n;
    }
    (void)close(fd);
    buf[got] = '\0';
    return (long)got;
}

static int check_ed25519(void) {
    char *const gen[] = {
        (char *)"/boot/ssh-keygen",
        (char *)"-t",
        (char *)"ed25519",
        (char *)"-N",
        (char *)"",
        (char *)"-f",
        (char *)KEY_DIR "/id_ed25519",
        (char *)"-C",
        (char *)"sshtest",
        (char *)"-q",
        NULL,
    };
    if (run_keygen(gen) != 0) {
        return -1;
    }
    struct stat st = {0};
    if (stat(KEY_DIR "/id_ed25519", &st) != 0 || st.st_size == 0) {
        printf("[FAIL] sshtest: missing Ed25519 private key\n");
        return -1;
    }
    char pub[1024];
    if (read_small(KEY_DIR "/id_ed25519.pub", pub, sizeof(pub)) < 0) {
        printf("[FAIL] sshtest: missing Ed25519 public key\n");
        return -1;
    }
    /* OpenSSH public key line: "ssh-ed25519 <base64 blob> <comment>". */
    if (strncmp(pub, "ssh-ed25519 AAAA", 16) != 0) {
        printf("[FAIL] sshtest: bad Ed25519 public key line: %.32s\n", pub);
        return -1;
    }
    char *const fp[] = {
        (char *)"/boot/ssh-keygen",        (char *)"-l", (char *)"-f",
        (char *)KEY_DIR "/id_ed25519.pub", NULL,
    };
    char fp_out[256] = {0};
    if (run_keygen_capture(fp, fp_out, sizeof(fp_out)) != 0 ||
        strstr(fp_out, "256 SHA256:") == NULL ||
        strstr(fp_out, "sshtest") == NULL) {
        printf("[FAIL] sshtest: bad Ed25519 fingerprint: %.64s\n", fp_out);
        return -1;
    }
    printf("[OK] sshtest ssh-keygen Ed25519 keygen, public key, and "
           "fingerprint verified\n");
    return 0;
}

static int check_rsa(void) {
    char *const gen[] = {
        (char *)"/boot/ssh-keygen",
        (char *)"-t",
        (char *)"rsa",
        (char *)"-b",
        (char *)"2048",
        (char *)"-N",
        (char *)"",
        (char *)"-f",
        (char *)KEY_DIR "/id_rsa",
        (char *)"-q",
        NULL,
    };
    if (run_keygen(gen) != 0) {
        return -1;
    }
    struct stat st = {0};
    if (stat(KEY_DIR "/id_rsa", &st) != 0 || st.st_size == 0) {
        printf("[FAIL] sshtest: missing RSA private key\n");
        return -1;
    }
    char pub[1024];
    if (read_small(KEY_DIR "/id_rsa.pub", pub, sizeof(pub)) < 0) {
        printf("[FAIL] sshtest: missing RSA public key\n");
        return -1;
    }
    if (strncmp(pub, "ssh-rsa AAAA", 12) != 0) {
        printf("[FAIL] sshtest: bad RSA public key line: %.32s\n", pub);
        return -1;
    }
    char *const fp[] = {
        (char *)"/boot/ssh-keygen",    (char *)"-l", (char *)"-f",
        (char *)KEY_DIR "/id_rsa.pub", NULL,
    };
    char fp_out[256] = {0};
    if (run_keygen_capture(fp, fp_out, sizeof(fp_out)) != 0 ||
        strstr(fp_out, "2048 SHA256:") == NULL) {
        printf("[FAIL] sshtest: bad RSA fingerprint: %.64s\n", fp_out);
        return -1;
    }
    printf("[OK] sshtest ssh-keygen RSA-2048 keygen and public key verified\n");
    return 0;
}

static void cleanup_keys(void) {
    (void)unlink(KEY_DIR "/id_ed25519");
    (void)unlink(KEY_DIR "/id_ed25519.pub");
    (void)unlink(KEY_DIR "/id_rsa");
    (void)unlink(KEY_DIR "/id_rsa.pub");
    (void)rmdir(KEY_DIR);
}

int main(void) {
    /* A fresh key directory keeps repeat boots deterministic. */
    cleanup_keys();
    if (mkdir(KEY_DIR, 0755) != 0 && errno != EEXIST) {
        printf("[FAIL] sshtest: mkdir %s failed (errno=%d)\n", KEY_DIR, errno);
        return 1;
    }

    int rc = 1;
    if (check_ed25519() == 0 && check_rsa() == 0) {
        rc = 0;
    }
    cleanup_keys();
    return rc;
}
