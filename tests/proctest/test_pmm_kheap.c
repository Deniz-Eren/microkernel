/**
 * @file     test_pmm_kheap.c
 * @brief    Direct Ring 3 PMM frame accounting, COW refcount, and kheap tests
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: VER_MEM_0002 */

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/intr.h>
#include <sys/ipc.h>
#include <sys/mman.h>
#include <sys/vm.h>
#include <sys/wait.h>
#include <unistd.h>

#define PMM_TEST_PAGES 512u
#define PMM_TEST_BYTES (PMM_TEST_PAGES * 4096u)
#define PMM_RECLAIM_MIN (384u * 4096u)
#define KHEAP_SHM_PAGES 256u
#define KHEAP_SHM_BYTES (KHEAP_SHM_PAGES * 4096u)
#define KHEAP_SHM_ROUNDS 512u
#define KHEAP_LEAK_LIMIT (512u * 1024u)

static int test_pmm_direct(void) {
    long va = VMMap(0, PMM_TEST_BYTES, VM_PROT_READ | VM_PROT_WRITE,
                    VM_MAP_PRIVATE | VM_MAP_ANON);
    if (va < 0) {
        printf("[FAIL] proctest PMM VMMap(%u) -> %ld\n", PMM_TEST_BYTES, va);
        return -1;
    }

    volatile uint8_t *buf = (volatile uint8_t *)(uintptr_t)va;
    for (uint32_t p = 0; p < PMM_TEST_PAGES; p++) {
        uint8_t tag = (uint8_t)((p * 37u + 13u) & 0xFFu);
        buf[p * 4096u] = tag;
        buf[p * 4096u + 4095u] = (uint8_t)(tag ^ 0xA5u);
    }
    for (uint32_t p = 0; p < PMM_TEST_PAGES; p++) {
        uint8_t tag = (uint8_t)((p * 37u + 13u) & 0xFFu);
        if (buf[p * 4096u] != tag ||
            buf[p * 4096u + 4095u] != (uint8_t)(tag ^ 0xA5u)) {
            printf("[FAIL] proctest PMM page %u isolation mismatch\n", p);
            (void)VMUnmap((uintptr_t)va, PMM_TEST_BYTES);
            return -1;
        }
    }

    struct __k_sys_stats mid = {0};
    struct __k_sys_stats after = {0};
    if (SysStats(&mid) != 0) {
        printf("[FAIL] proctest PMM SysStats(mid) failed\n");
        (void)VMUnmap((uintptr_t)va, PMM_TEST_BYTES);
        return -1;
    }
    if (VMUnmap((uintptr_t)va, PMM_TEST_BYTES) != 0) {
        printf("[FAIL] proctest PMM VMUnmap failed\n");
        return -1;
    }
    if (SysStats(&after) != 0 || after.pmm_free_bytes < mid.pmm_free_bytes ||
        after.pmm_free_bytes - mid.pmm_free_bytes < PMM_RECLAIM_MIN) {
        printf("[FAIL] proctest PMM reclaim mid=%llu after=%llu\n",
               (unsigned long long)mid.pmm_free_bytes,
               (unsigned long long)after.pmm_free_bytes);
        return -1;
    }

    /* Verify COW frame refcount isolation across fork() and reclamation. */
    long cow_va = VMMap(0, 4096u, VM_PROT_READ | VM_PROT_WRITE,
                        VM_MAP_PRIVATE | VM_MAP_ANON);
    if (cow_va < 0) {
        printf("[FAIL] proctest PMM COW VMMap -> %ld\n", cow_va);
        return -1;
    }
    volatile uint8_t *cp = (volatile uint8_t *)(uintptr_t)cow_va;
    cp[0] = 0x11u;
    cp[1] = 0x22u;
    cp[2] = 0x33u;

    pid_t pid = fork();
    if (pid < 0) {
        printf("[FAIL] proctest PMM COW fork errno=%d\n", errno);
        (void)VMUnmap((uintptr_t)cow_va, 4096u);
        return -1;
    }
    if (pid == 0) {
        if (cp[0] != 0x11u || cp[1] != 0x22u || cp[2] != 0x33u) {
            _exit(2);
        }
        cp[1] = 0xEEu;
        if (cp[0] != 0x11u || cp[1] != 0xEEu || cp[2] != 0x33u) {
            _exit(3);
        }
        _exit(0);
    }
    int st = 0;
    while (waitpid(pid, &st, 0) < 0 && errno == EINTR) {
    }
    if (!WIFEXITED(st) || WEXITSTATUS(st) != 0 || cp[0] != 0x11u ||
        cp[1] != 0x22u || cp[2] != 0x33u) {
        printf("[FAIL] proctest PMM COW child st=0x%x parent=%02x,%02x\n", st,
               cp[0], cp[1]);
        (void)VMUnmap((uintptr_t)cow_va, 4096u);
        return -1;
    }
    if (VMUnmap((uintptr_t)cow_va, 4096u) != 0) {
        printf("[FAIL] proctest PMM COW VMUnmap failed\n");
        return -1;
    }

    /* Unprivileged Ring 3 processes must not allocate contiguous DMA frames. */
    uint64_t dma_phys = 0;
    long dma_rc = DMAAlloc(4096u, &dma_phys);
    if (dma_rc != -EPERM) {
        printf("[FAIL] proctest unprivileged DMAAlloc -> %ld (want -EPERM)\n",
               dma_rc);
        return -1;
    }

    printf("[OK] PMM 4 KiB frame alloc, COW refcount, and reclamation "
           "verified\n");
    return 0;
}

static int test_kheap_direct(void) {
    /* Each ftruncate(fd, 256 * 4096) allocates a 2048 B frame-pointer array via
     * kzalloc(), and ftruncate(fd, 0) releases it via kfree(). Across 512
     * rounds (> 1 MiB of kheap traffic), deleting kfree() leaks > 1 MiB of
     * kernel heap pages and exceeds KHEAP_LEAK_LIMIT (512 KiB). */
    int fd = shm_open("/kheap_reuse_test", O_CREAT | O_RDWR, 0600);
    if (fd < 0) {
        printf("[FAIL] proctest kheap shm_open errno=%d\n", errno);
        return -1;
    }

    for (uint32_t i = 0; i < 4u; i++) {
        if (ftruncate(fd, (off_t)KHEAP_SHM_BYTES) != 0 ||
            ftruncate(fd, 0) != 0) {
            printf("[FAIL] proctest kheap warmup round %u errno=%d\n", i,
                   errno);
            (void)close(fd);
            (void)shm_unlink("/kheap_reuse_test");
            return -1;
        }
    }

    struct __k_sys_stats before = {0};
    if (SysStats(&before) != 0) {
        printf("[FAIL] proctest kheap SysStats(before) failed\n");
        (void)close(fd);
        (void)shm_unlink("/kheap_reuse_test");
        return -1;
    }

    for (uint32_t i = 0; i < KHEAP_SHM_ROUNDS; i++) {
        if (ftruncate(fd, (off_t)KHEAP_SHM_BYTES) != 0 ||
            ftruncate(fd, 0) != 0) {
            printf("[FAIL] proctest kheap ftruncate round %u errno=%d\n", i,
                   errno);
            (void)close(fd);
            (void)shm_unlink("/kheap_reuse_test");
            return -1;
        }
    }

    (void)close(fd);
    if (shm_unlink("/kheap_reuse_test") != 0) {
        printf("[FAIL] proctest kheap shm_unlink errno=%d\n", errno);
        return -1;
    }

    struct __k_sys_stats after = {0};
    if (SysStats(&after) != 0) {
        printf("[FAIL] proctest kheap SysStats(after) failed\n");
        return -1;
    }
    if (before.pmm_free_bytes > after.pmm_free_bytes &&
        before.pmm_free_bytes - after.pmm_free_bytes > KHEAP_LEAK_LIMIT) {
        printf("[FAIL] proctest kheap leak before=%llu after=%llu\n",
               (unsigned long long)before.pmm_free_bytes,
               (unsigned long long)after.pmm_free_bytes);
        return -1;
    }

    printf("[OK] kheap alloc and free-list reuse verified\n");
    return 0;
}

int test_pmm_kheap_direct(void) {
    if (test_pmm_direct() != 0) {
        return -1;
    }
    if (test_kheap_direct() != 0) {
        return -1;
    }
    return 0;
}
