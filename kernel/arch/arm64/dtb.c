/**
 * @file     dtb.c
 * @brief    arm64 flattened device tree RAM and reserved range discovery
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_BOOT_0010 COMP_MEM_0006 */

#include <stddef.h>
#include <stdint.h>
#include <kernel/arch.h>
#include <kernel/pmm.h>
#include <kernel/printk.h>
#include <kernel/vmm.h>
#include "arm64.h"

/* Flattened device tree tokens and header layout (device tree specification).
 */
#define FDT_MAGIC 0xD00DFEEDu
#define FDT_BEGIN_NODE 1u
#define FDT_END_NODE 2u
#define FDT_PROP 3u
#define FDT_NOP 4u
#define FDT_END 9u

#define FDT_HEADER_SIZE 40u
#define FDT_MAX_SIZE (16u * 1024u * 1024u)
#define FDT_MAX_DEPTH 16u

#define DT_MAX_RAM_RANGES 8u
#define DT_MAX_RESERVED 16u
#define DT_MAX_USABLE 8u
#define DT_MAX_CPUS 8u
#define DT_BOOTARGS_MAX 128u

/* Device tree specification defaults for missing cell properties. */
#define DT_DEFAULT_ADDR_CELLS 2u
#define DT_DEFAULT_SIZE_CELLS 2u

typedef struct {
    uint64_t base;
    uint64_t len;
} dt_range_t;

static dt_range_t g_ram[DT_MAX_RAM_RANGES];
static size_t g_ram_count;
static dt_range_t g_reserved[DT_MAX_RESERVED];
static size_t g_reserved_count;
static arch_mem_range_t g_usable[DT_MAX_USABLE];
static size_t g_usable_count;
static dt_range_t g_dtb_window;
static uint64_t g_ram_bytes;
static uint64_t g_usable_bytes;
static int g_dtb_present;

/* /chosen boot handoff: initrd window and kernel command line. */
static uint64_t g_initrd_start;
static uint64_t g_initrd_end;
static char g_bootargs[DT_BOOTARGS_MAX];

/* /cpus spin-table release entries (one per secondary core). */
static dtb_cpu_t g_cpus[DT_MAX_CPUS];
static size_t g_cpu_count;

/* Pending /cpus cpu child node while its properties parse. */
typedef struct {
    uint32_t hw_id;
    uint64_t release_addr;
    int valid;
} dt_cpu_pending_t;

static dt_cpu_pending_t g_cpu_pending;

static uint32_t fdt_u32(const uint8_t *blob, uint64_t off) {
    return ((uint32_t)blob[off] << 24) | ((uint32_t)blob[off + 1] << 16) |
           ((uint32_t)blob[off + 2] << 8) | (uint32_t)blob[off + 3];
}

static uint64_t fdt_u64(const uint8_t *blob, uint64_t off) {
    return ((uint64_t)fdt_u32(blob, off) << 32) | fdt_u32(blob, off + 4);
}

static void dtb_add_range(dt_range_t *list, size_t cap, size_t *count,
                          uint64_t base, uint64_t len) {
    if (*count >= cap || len == 0) {
        return;
    }
    list[*count].base = base;
    list[*count].len = len;
    (*count)++;
}

static void dtb_sort_ranges(dt_range_t *list, size_t count) {
    for (size_t i = 1; i < count; i++) {
        dt_range_t key = list[i];
        size_t j = i;
        while (j > 0 && list[j - 1].base > key.base) {
            list[j] = list[j - 1];
            j--;
        }
        list[j] = key;
    }
}

/* Merge overlapping and touching reserved ranges so the subtraction pass can
 * walk the list in one ordered sweep. */
static void dtb_coalesce_reserved(void) {
    dtb_sort_ranges(g_reserved, g_reserved_count);
    size_t out = 0;
    for (size_t i = 0; i < g_reserved_count; i++) {
        dt_range_t *last = (out > 0) ? &g_reserved[out - 1] : NULL;
        if (last && g_reserved[i].base <= last->base + last->len) {
            uint64_t end = g_reserved[i].base + g_reserved[i].len;
            uint64_t last_end = last->base + last->len;
            if (end > last_end) {
                last->len = end - last->base;
            }
        } else {
            g_reserved[out++] = g_reserved[i];
        }
    }
    g_reserved_count = out;
}

/* Build the usable map: each RAM range minus the coalesced reserved ranges. */
static void dtb_build_usable(void) {
    for (size_t r = 0; r < g_ram_count; r++) {
        uint64_t cursor = g_ram[r].base;
        uint64_t end = g_ram[r].base + g_ram[r].len;
        for (size_t s = 0; s < g_reserved_count && cursor < end; s++) {
            uint64_t rb = g_reserved[s].base;
            uint64_t re = rb + g_reserved[s].len;
            if (re <= cursor || rb >= end) {
                continue;
            }
            if (rb > cursor && g_usable_count < DT_MAX_USABLE) {
                g_usable[g_usable_count].base = cursor;
                g_usable[g_usable_count].len = rb - cursor;
                g_usable[g_usable_count].type = ARCH_MEM_USABLE;
                g_usable_bytes += rb - cursor;
                g_usable_count++;
            }
            if (re > cursor) {
                cursor = re;
            }
        }
        if (cursor < end && g_usable_count < DT_MAX_USABLE) {
            g_usable[g_usable_count].base = cursor;
            g_usable[g_usable_count].len = end - cursor;
            g_usable[g_usable_count].type = ARCH_MEM_USABLE;
            g_usable_bytes += end - cursor;
            g_usable_count++;
        }
    }
}

/* The PMM gap logic walks the usable map in ascending base order. */
static void dtb_sort_usable(void) {
    for (size_t i = 1; i < g_usable_count; i++) {
        arch_mem_range_t key = g_usable[i];
        size_t j = i;
        while (j > 0 && g_usable[j - 1].base > key.base) {
            g_usable[j] = g_usable[j - 1];
            j--;
        }
        g_usable[j] = key;
    }
}

/* Match a node name against "base" or "base@unit-address". */
static int dtb_node_name_is(const uint8_t *blob, uint64_t name, uint64_t end,
                            const char *base) {
    uint64_t i = 0;
    while (base[i] != 0) {
        if (name + i >= end || blob[name + i] != (uint8_t)base[i]) {
            return 0;
        }
        i++;
    }
    if (name + i >= end) {
        return 0;
    }
    return blob[name + i] == 0 || blob[name + i] == '@';
}

/* Compare a property name from the strings block against a literal. */
static int dtb_prop_name_is(const uint8_t *blob, uint64_t name, uint64_t end,
                            const char *literal) {
    uint64_t i = 0;
    while (literal[i] != 0) {
        if (name + i >= end || blob[name + i] != (uint8_t)literal[i]) {
            return 0;
        }
        i++;
    }
    return name + i < end && blob[name + i] == 0;
}

/* Parse every entry of one `reg` property with the node cell counts. */
static void dtb_parse_reg(const uint8_t *blob, uint64_t val, uint32_t val_len,
                          uint32_t addr_cells, uint32_t size_cells,
                          int for_ram) {
    uint32_t cells = addr_cells + size_cells;
    if (addr_cells == 0 || addr_cells > 2 || size_cells == 0 ||
        size_cells > 2 || cells == 0 || (val_len % (cells * 4u)) != 0) {
        return;
    }
    for (uint32_t off = 0; off + cells * 4u <= val_len; off += cells * 4u) {
        uint64_t base = 0;
        uint64_t len = 0;
        for (uint32_t c = 0; c < addr_cells; c++) {
            base = (base << 32) | fdt_u32(blob, val + off + c * 4u);
        }
        for (uint32_t c = 0; c < size_cells; c++) {
            len =
                (len << 32) | fdt_u32(blob, val + off + (addr_cells + c) * 4u);
        }
        if (for_ram) {
            dtb_add_range(g_ram, DT_MAX_RAM_RANGES, &g_ram_count, base, len);
            g_ram_bytes += len;
        } else {
            dtb_add_range(g_reserved, DT_MAX_RESERVED, &g_reserved_count, base,
                          len);
        }
    }
}

/* Walk the structure block for RAM nodes and reserved-memory children. The root
 * node sits at depth 1, its children at depth 2. */
static int dtb_walk_structure(const uint8_t *blob, uint32_t off_struct,
                              uint32_t size_struct, uint32_t off_strings,
                              uint32_t size_strings, uint32_t totalsize) {
    uint32_t addr_stack[FDT_MAX_DEPTH];
    uint32_t size_stack[FDT_MAX_DEPTH];
    uint32_t addr_cells = DT_DEFAULT_ADDR_CELLS;
    uint32_t size_cells = DT_DEFAULT_SIZE_CELLS;
    uint32_t depth = 0;
    int in_memory = 0;
    int in_rsvmem = 0;
    int in_chosen = 0;
    int in_cpus = 0;
    int in_cpu_node = 0;
    uint64_t strings_end = off_strings;
    if (size_strings <= totalsize - off_strings) {
        strings_end = off_strings + (uint64_t)size_strings;
    }
    uint64_t end = off_struct + (uint64_t)size_struct;
    if (end > totalsize) {
        end = totalsize;
    }
    uint64_t pos = off_struct;

    while (pos + 4 <= end) {
        uint32_t token = fdt_u32(blob, pos);
        pos += 4;
        if (token == FDT_BEGIN_NODE) {
            uint64_t name = pos;
            while (pos < end && blob[pos] != 0) {
                pos++;
            }
            if (pos >= end) {
                return -1;
            }
            pos++;
            pos = (pos + 3u) & ~(uint64_t)3u;
            if (depth < FDT_MAX_DEPTH) {
                addr_stack[depth] = addr_cells;
                size_stack[depth] = size_cells;
            }
            depth++;
            if (depth == 2) {
                in_memory = dtb_node_name_is(blob, name, end, "memory");
                in_rsvmem =
                    dtb_node_name_is(blob, name, end, "reserved-memory");
                in_chosen = dtb_node_name_is(blob, name, end, "chosen");
                in_cpus = dtb_node_name_is(blob, name, end, "cpus");
            } else if (depth == 3 && in_cpus) {
                /* Start one cpu child node under /cpus. */
                in_cpu_node = 1;
                g_cpu_pending.hw_id = 0;
                g_cpu_pending.release_addr = 0;
                g_cpu_pending.valid = 1;
            }
        } else if (token == FDT_END_NODE) {
            if (depth == 3 && in_cpus && in_cpu_node) {
                in_cpu_node = 0;
                if (g_cpu_pending.valid && g_cpu_pending.release_addr != 0 &&
                    g_cpu_count < DT_MAX_CPUS) {
                    g_cpus[g_cpu_count].hw_id = g_cpu_pending.hw_id & 0xFFu;
                    g_cpus[g_cpu_count].release_addr =
                        g_cpu_pending.release_addr;
                    g_cpu_count++;
                }
            }
            if (depth == 2) {
                in_memory = 0;
                in_rsvmem = 0;
                in_chosen = 0;
                in_cpus = 0;
            }
            if (depth > 0) {
                depth--;
                if (depth < FDT_MAX_DEPTH) {
                    addr_cells = addr_stack[depth];
                    size_cells = size_stack[depth];
                }
            }
        } else if (token == FDT_PROP) {
            if (pos + 8 > end) {
                return -1;
            }
            uint32_t val_len = fdt_u32(blob, pos);
            uint32_t name_off = fdt_u32(blob, pos + 4);
            uint64_t val = pos + 8;
            uint64_t name = off_strings + (uint64_t)name_off;
            pos = (val + val_len + 3u) & ~(uint64_t)3u;
            if (name >= strings_end || val + val_len > end) {
                return -1;
            }
            if (dtb_prop_name_is(blob, name, strings_end, "#address-cells") &&
                val_len == 4) {
                addr_cells = fdt_u32(blob, val);
            } else if (dtb_prop_name_is(blob, name, strings_end,
                                        "#size-cells") &&
                       val_len == 4) {
                size_cells = fdt_u32(blob, val);
            } else if (in_cpus && in_cpu_node && depth == 3) {
                /* Spin-table cpu node properties (device tree specification:
                 * reg carries the MPIDR affinity, cpu-release-addr the 64-bit
                 * hold address, status gates the core). */
                if (dtb_prop_name_is(blob, name, strings_end, "device_type") &&
                    (val_len != 4 || blob[val] != 'c' || blob[val + 1] != 'p' ||
                     blob[val + 2] != 'u' || blob[val + 3] != 0)) {
                    g_cpu_pending.valid = 0;
                } else if (dtb_prop_name_is(blob, name, strings_end,
                                            "cpu-release-addr") &&
                           (val_len == 4 || val_len == 8)) {
                    g_cpu_pending.release_addr =
                        (val_len == 4) ? fdt_u32(blob, val)
                                       : ((uint64_t)fdt_u32(blob, val) << 32) |
                                             fdt_u32(blob, val + 4);
                } else if (dtb_prop_name_is(blob, name, strings_end, "reg") &&
                           val_len >= 4 && (val_len % 4u) == 0) {
                    /* The affinity lives in the last reg cell (Aff0 for the
                     * single-cluster BCM2711 cores). */
                    g_cpu_pending.hw_id = fdt_u32(blob, val + val_len - 4u);
                } else if (dtb_prop_name_is(blob, name, strings_end,
                                            "status") &&
                           val_len == 9 && blob[val] == 'd' &&
                           blob[val + 1] == 'i' && blob[val + 2] == 's' &&
                           blob[val + 3] == 'a' && blob[val + 4] == 'b' &&
                           blob[val + 5] == 'l' && blob[val + 6] == 'e' &&
                           blob[val + 7] == 'd' && blob[val + 8] == 0) {
                    /* Only an explicit "disabled" value removes the core. */
                    g_cpu_pending.valid = 0;
                }
            } else if (dtb_prop_name_is(blob, name, strings_end, "reg")) {
                if (in_memory && depth == 2) {
                    dtb_parse_reg(blob, val, val_len, addr_cells, size_cells,
                                  1);
                } else if (in_rsvmem && depth == 3) {
                    dtb_parse_reg(blob, val, val_len, addr_cells, size_cells,
                                  0);
                }
            } else if (in_chosen && depth == 2) {
                /* QEMU and boot loadables emit the initrd bounds as one 8-byte
                 * big-endian value or one 4-byte cell; accept both. */
                if (dtb_prop_name_is(blob, name, strings_end,
                                     "linux,initrd-start") &&
                    (val_len == 4 || val_len == 8)) {
                    g_initrd_start = (val_len == 4) ? fdt_u32(blob, val)
                                                    : fdt_u64(blob, val);
                } else if (dtb_prop_name_is(blob, name, strings_end,
                                            "linux,initrd-end") &&
                           (val_len == 4 || val_len == 8)) {
                    g_initrd_end = (val_len == 4) ? fdt_u32(blob, val)
                                                  : fdt_u64(blob, val);
                } else if (dtb_prop_name_is(blob, name, strings_end,
                                            "bootargs")) {
                    uint64_t n = (val_len < DT_BOOTARGS_MAX - 1u)
                                     ? val_len
                                     : DT_BOOTARGS_MAX - 1u;
                    for (uint64_t c = 0; c < n; c++) {
                        g_bootargs[c] = (char)blob[val + c];
                    }
                    g_bootargs[n] = '\0';
                }
            }
        } else if (token == FDT_END) {
            return 0;
        } else if (token != FDT_NOP) {
            return -1;
        }
    }
    return -1;
}

static int dtb_parse(const uint8_t *blob, uint64_t *totalsize_out) {
    if (fdt_u32(blob, 0) != FDT_MAGIC) {
        return -1;
    }
    uint32_t totalsize = fdt_u32(blob, 4);
    if (totalsize < FDT_HEADER_SIZE || totalsize > FDT_MAX_SIZE) {
        return -1;
    }
    uint32_t off_struct = fdt_u32(blob, 8);
    uint32_t off_strings = fdt_u32(blob, 12);
    uint32_t off_rsvmap = fdt_u32(blob, 16);
    uint32_t version = fdt_u32(blob, 20);
    uint32_t size_strings = fdt_u32(blob, 32);
    uint32_t size_struct = fdt_u32(blob, 36);
    if (version < 17u || off_rsvmap < FDT_HEADER_SIZE ||
        off_rsvmap > totalsize || off_struct < off_rsvmap ||
        off_struct > totalsize || off_strings > totalsize ||
        size_struct > totalsize - off_struct) {
        return -1;
    }

    /* Memory reservation block: stop at the {0, 0} terminator entry and stay
     * inside off_dt_struct, which bounds stale bytes after the terminator. */
    for (uint64_t off = off_rsvmap; off + 16u <= off_struct; off += 16u) {
        uint64_t base = fdt_u64(blob, off);
        uint64_t len = fdt_u64(blob, off + 8u);
        if (base == 0 && len == 0) {
            break;
        }
        dtb_add_range(g_reserved, DT_MAX_RESERVED, &g_reserved_count, base,
                      len);
    }

    if (dtb_walk_structure(blob, off_struct, size_struct, off_strings,
                           size_strings, totalsize) != 0) {
        return -1;
    }
    *totalsize_out = totalsize;
    return 0;
}

void arm64_dtb_init(uint64_t dtb_phys) {
    g_dtb_present = 0;
    g_cpu_count = 0;
    g_initrd_start = 0;
    g_initrd_end = 0;
    g_bootargs[0] = '\0';
    if (dtb_phys == 0) {
        printk("[microkernel] arm64 boot without DTB pointer: "
               "PMM and kheap stay disabled\n");
        return;
    }
    /* The MMU is up: read the blob through the higher-half direct map. */
    const uint8_t *blob = (const uint8_t *)phys_to_virt(dtb_phys);
    uint64_t totalsize = 0;
    if (dtb_parse(blob, &totalsize) != 0 || g_ram_count == 0) {
        printk("[microkernel] arm64 DTB at phys %p is not a usable FDT: "
               "PMM and kheap stay disabled\n",
               (void *)(uintptr_t)dtb_phys);
        return;
    }

    dtb_coalesce_reserved();
    dtb_build_usable();
    dtb_sort_usable();

    g_dtb_window.base = dtb_phys & ~0xFFFULL;
    g_dtb_window.len =
        ((dtb_phys + totalsize + 0xFFFULL) & ~0xFFFULL) - g_dtb_window.base;
    g_dtb_present = 1;

    printk("[microkernel] DTB at phys %p (%llu bytes)\n",
           (void *)(uintptr_t)dtb_phys, (unsigned long long)totalsize);
    printk("[OK] arm64 DTB RAM discovery: %llu of %llu MiB usable\n",
           (unsigned long long)(g_usable_bytes >> 20),
           (unsigned long long)(g_ram_bytes >> 20));
    if (g_initrd_end > g_initrd_start) {
        printk("[OK] arm64 DTB initrd at phys %p (%llu KiB)\n",
               (void *)(uintptr_t)g_initrd_start,
               (unsigned long long)((g_initrd_end - g_initrd_start) >> 10));
    }
}

int arm64_dtb_present(void) {
    return g_dtb_present;
}

const dtb_cpu_t *arm64_dtb_cpus(size_t *count) {
    *count = g_cpu_count;
    return g_cpus;
}

const arch_mem_range_t *arch_boot_mem_map(size_t *count) {
    *count = g_usable_count;
    return g_usable;
}

void arch_boot_mem_reserve(void) {
    /* Physical page 0 stays reserved so the 0 frame value keeps its meaning as
     * the allocation failure sentinel across the portable core. */
    pmm_reserve(0, 4096);
    /* The device tree blob stays loader-owned memory. */
    pmm_reserve(g_dtb_window.base, g_dtb_window.len);
    /* The initrd bootfs window stays loader-owned memory. */
    if (g_initrd_end > g_initrd_start) {
        uint64_t base = g_initrd_start & ~0xFFFULL;
        uint64_t end = (g_initrd_end + 0xFFFULL) & ~0xFFFULL;
        pmm_reserve(base, end - base);
    }
}

void arch_boot_initrd(uint64_t *phys, uint64_t *size) {
    if (g_initrd_end > g_initrd_start) {
        *phys = g_initrd_start;
        *size = g_initrd_end - g_initrd_start;
    } else {
        *phys = 0;
        *size = 0;
    }
}

const char *arch_boot_cmdline(void) {
    return g_bootargs;
}

void arch_boot_info_fill(boot_info_t *bi) {
    /* BCM2711 discovers no ACPI tables; the PL011 console is fixed hardware and
     * the GIC-400 needs no boot info handoff fields. */
    bi->rsdp_phys = 0;
    bi->ioapic_phys = 0;
    bi->serial_port = 0;
    bi->serial_gsi = 0;
    bi->rtc_gsi = 0;
}
