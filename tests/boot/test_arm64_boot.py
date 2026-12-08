##
# @file     test_arm64_boot.py
# @brief    CTest QEMU boot check for the arm64 (BCM2711) kernel on raspi4b
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Boot the arm64 kernel in QEMU -M raspi4b and assert serial output.

The test converts the arm64 kernel ELF into a raw ``kernel8.img`` with
``llvm-objcopy``, builds a device tree blob with a ``/memory`` node, a
``/memreserve/`` entry, and a ``/reserved-memory`` child, and boots both in QEMU
``-M raspi4b`` with ``-dtb`` so the kernel receives the standard ``x0`` DTB
pointer. The ``-initrd`` option loads the ``boot.tar`` ustar bootfs; QEMU
publishes its physical window through ``/chosen`` ``linux,initrd-start`` and
``linux,initrd-end``, which the kernel DTB parser reads. The bootfs also carries
the static arm64 ``libc.a`` Ring 3 tests (``heaptest``, ``mathtest``,
``simdtest``), which the kernel spawns and waits for after the ``EL0`` test. It
pipes the PL011 serial output (``-serial stdio``) and matches a list of anchored
expectations unordered, because the SMP server startup verdicts interleave
across the four cores. The expectations cover the boot path, the W^X memory map,
the ``EL1`` scheduler self tests (``sys_sched_yield`` alternation, forced
preemption switches, the ``CNTP``-driven monotonic clock, and ``NEON/FP`` state
isolation across context switches), and the ``EL0`` port: the ELF64 loader maps
the ``el0test`` binary from ``boot.tar`` and the binary enters Ring 3 and
exercises ``svc #0`` syscalls. The bootfs also carries the static Ring 3 server
stack: ``sysproc`` owns PID 1 and channel 1 as the name server, ``ttyserv``
verifies the PL011 GIC-400 SPI 121 (INTID 153) pulse path, ``rtcdrv`` receives
three BCM2711 System Timer SPI 67 (INTID 99) pulses, and ``pipeserv``,
``sockserv``, ``vfsserv``, and ``ipcserv`` record their service paths. The
static Ring 3 tests ``ipccli``, ``drvtest``, ``vfstest``, ``socktest``, and
``usbtest`` run against that stack with their stdout flowing through
``/dev/tty``. The shared sysroot port libraries ``libz.so.1``,
``libcrypto.so.3``, and ``libssl.so.3`` load through the dynamic loader stage
for the ``zlibtest`` and ``openssltest`` verdicts, and the shared sysroot port
binaries ``zic``, ``zdump``, ``tzselect``, and ``tar`` back the ``tztest`` and
``tartest`` verdicts. The static Ring 3 port tests ``sigtest``, ``proctest``,
``timetest``, ``pthreadtest``, ``forkpipetest``, ``aiotest``, ``canceltest``,
``libctest``, ``shmtest``, ``ttytest``, and ``stdiotest`` then exercise the
portable signal, fork/execve/COW, timer, pthreads, AIO, cancellation, SHM, and
stdio core modules; the dynamically linked ``sh``, ``true``, ``false``, and
``exechelper`` bootfs helpers back the ``proctest`` and
``forkpipetest``/``stdiotest`` exec and ``system()`` probes. The boot carries a
raw ``-drive if=sd`` SD image: the Ring 3 ``blkdrv`` server probes the BCM2711
EMMC2/SDHCI windows over the GIC-400 SPI 126 (INTID 158) pulse path, registers
``/dev/blk``, and ``vfsserv`` mounts the writable ``ext2`` filesystem on
``/mnt``. The ``blktest`` and ``ext2test`` verdicts check the storage stack. The
dynamic loader stage maps ``/boot/ld.so`` and the shared ``libc.so`` for the
dynamically linked ``sh`` and ``bin/`` utilities, and the ``shtest``,
``utilstest``, ``jobtest``, and ``stresstest`` verdicts close the run. It
terminates QEMU immediately once every expectation matches or a fatal fault
appears, and fails on QEMU errors, timeouts, or missing lines.
"""

# need:: VER_BOOT_0005 VER_BOOT_0006 VER_BOOT_0008 VER_BOOT_0009 VER_BOOT_0010
# need:: VER_BOOT_0011 VER_BOOT_0012 VER_BOOT_0014 VER_IPC_0017 VER_IPC_0018
# need:: VER_IPC_0019 VER_MEM_0005 VER_PROC_0012

from __future__ import annotations

import argparse
import re
import signal
import struct
import subprocess
import sys
import threading
import time
from pathlib import Path

# Ordered regex expectations anchored to [OK] lines and boot banners.
EXPECTATIONS = (
    r"\[microkernel\] Microkernel \(arm64, ARM64\) booting",
    r"\[OK\] arm64 PM watchdog Lean differential vectors verified \(8 cases\)",
    r"\[OK\] arm64 PM watchdog armed",
    r"\[OK\] arm64 higher-half kernel image verified",
    r"\[OK\] arm64 W\^X VMSAv8-64 maps verified",
    r"\[OK\] arm64 DTB RAM discovery",
    r"\[OK\] arm64 DTB initrd at phys",
    r"\[OK\] arm64 PMM 4 KiB frame allocator verified",
    r"\[OK\] arm64 kheap alloc and free verified",
    r"\[OK\] arm64 TTBR0_EL1 address space lifecycle verified",
    r"\[OK\] arm64 COW data abort and copy verified",
    r"\[OK\] arm64 IPC channel round trip verified",
    r"\[microkernel\] arm64 timer tick 3 delivered",
    r"\[OK\] arm64 raspi4b GIC timer MMU IPC verified",
    r"\[OK\] arm64 monotonic clock tracks CNTP ticks",
    r"\[sched\] 256-level SMP bitmap scheduler ready \(fpu=528 align=16\)",
    r"\[OK\] SMP online: 4 CPUs ready",
    r"\[proc\] spawned 'sysproc' pid=1",
    r"\[OK\] arm64 sched_yield alternation verified",
    r"\[OK\] arm64 priority preemption verified",
    r"\[OK\] arm64 NEON/FP isolation verified",
    r"\[OK\] arm64 cross-address-space IPC round trip verified",
    r"\[OK\] arm64 scatter-gather IOV IPC copy verified",
    r"\[OK\] arm64 IPC priority inheritance verified",
    r"\[OK\] arm64 IPC pulse wakeup verified",
    r"\[OK\] arm64 futex wait and wake verified",
    r"\[elf\] load seg va=",
    r"\[proc\] spawned 'el0test' pid=",
    r"\[OK\] arm64 EL0 svc #0 debug log verified",
    r"\[OK\] arm64 EL0 getpid verified \(pid=",
    r"\[OK\] arm64 EL0 test completed",
    r"\[proc\] spawned 'heaptest' pid=",
    r"\[OK\] mmap slab coalescing, alignment, and 20 MiB churn verified",
    r"\[OK\] large munmap reclamation, free errno, and realloc boundaries",
    r"\[OK\] 4-thread concurrent mmap malloc/calloc/realloc/free stress",
    r"\[proc\] spawned 'mathtest' pid=",
    r"\[OK\] <fenv\.h> rounding modes, exceptions, and math rounding",
    r"\[OK\] <math\.h> classification, hardware FMA, sqrt, cbrt, and hypot",
    r"\[OK\] <math\.h> exp, log, pow, erf/erfc, tgamma, and lgamma",
    r"\[OK\] <math\.h> trig, inverse trig \(acos/asin/atan2\), and hyperbolic",
    r"\[OK\] <complex\.h> and <tgmath\.h> arithmetic, trig, hyperbolic, and",
    r"\[proc\] spawned 'simdtest' pid=",
    r"\[OK\] arm64 NEON vectors, FMA, and FP rounding verified",
    r"\[OK\] preemptive FPCR and NEON q-register thread isolation verified",
    r"\[OK\] arm64 sysproc owns PID 1 and channel 1",
    r"\[OK\] ttyserv handled UART0 IRQ 153 pulse via GIC-400",
    r"\[OK\] ttyserv registered /dev/tty \(chanid=",
    r"\[OK\] name resolved /dev/echo -> pid=",
    r"\[OK\] ipc client done",
    r"\[OK\] unprivileged IOPLSet and AttachIntrEvent rejected with "
    r"EPERM",
    r"\[OK\] drvtest ReadMsgV/WriteMsgV /dev/rtc round trip succeeded "
    r"\(irqs=3\)",
    r"\[OK\] bootfs /boot readdir, ELF read, fstat, and EROFS verified",
    r"\[OK\] AF_UNIX socketpair, SOCK_CLOEXEC/SOCK_NONBLOCK, MSG_PEEK, and "
    r"shutdown verified",
    r"\[OK\] usb descriptors, EP0 enumeration, CDC, ring buffers, and DWC2 "
    r"core verified",
    # Ring 3 OpenSSH Portable port binaries through the dynamic loader stage.
    r"\[OK\] sshtest ssh-keygen Ed25519 keygen, public key, and fingerprint "
    r"verified",
    r"\[OK\] sshtest ssh-keygen RSA-2048 keygen and public key verified",
    # Ring 3 CDC-ECM usb-net NIC and TCP/IP/loopback network server.
    r"\[OK\] netserv usb-net ready: addr=",
    r"\[OK\] netserv registered /dev/net \(nic=usb-net\)",
    r"\[OK\] nettest usb-net ARP and ICMPv4 ping to 10\.0\.2\.2 verified",
    r"\[OK\] nettest loopback ICMPv4 \(127\.0\.0\.1\) and ICMPv6 \(::1\) echo "
    r"verified",
    r"\[OK\] nettest IPv4 and IPv6 UDP bind/send/recv/poll verified",
    r"\[OK\] nettest IPv4 and IPv6 TCP handshake, data, FIN, and RST "
    r"verified",
    r"\[OK\] <netinet/in\.h>, <netinet/tcp\.h>, <arpa/inet\.h>, <net/if\.h>, "
    r"and <netdb\.h> verified",
    r"\[OK\] POSIX AF_INET/AF_INET6 sockets, sendmsg/recvmsg, sockatmark, "
    r"and multi-server select verified",
    # Shared sysroot port libraries load through the dynamic loader stage:
    # libz.so.1 and the OpenSSL libssl.so.3/libcrypto.so.3 pair.
    r"\[OK\] zlib 1\.3\.1 sysroot libz\.so\.1 dynamic compress, "
    r"deflate/inflate, gzip, and crc32/adler32 verified",
    r"\[OK\] OpenSSL 3\.0\.15 sysroot libssl\.so\.3/libcrypto\.so\.3 dynamic "
    r"SHA-256, AES-GCM, RSA-2048, ECDSA-P256, Ed25519, and TLS 1\.3 verified",
    # Shared sysroot tzcode and bsdtar port binaries through the dynamic loader
    # stage: zic/zdump/tzselect with IANA tzdata, and tar round trips.
    r"\[OK\] tzcode zic compiled IANA tzdata TZif and zdump/tzselect "
    r"verified",
    r"\[OK\] tar \.tar and \.tar\.gz creation, list, extraction, and ldd "
    r"linkage verified",
    # Static Ring 3 process, signal, SHM, and pthreads port tests over the
    # portable fork/execve/COW, signal, SHM, timer, and futex core modules.
    r"\[OK\] sigaction rejects SIGKILL and SIGSTOP with EINVAL",
    r"\[OK\] signal mask saved and restored across sigreturn",
    r"\[OK\] sigqueue and sigwaitinfo queued value verified",
    r"\[OK\] pause slept until SIGALRM and returned EINTR",
    r"\[OK\] sigtest raising SIGUSR2 \(unhandled\)",
    r"\[sig\] pid [0-9]+ tid [0-9]+ terminated by signal 12",
    r"\[OK\] VMMap/mmap W\^X, mprotect, msync, and munmap verified",
    r"\[OK\] ProcCreate spawned procchild pid=",
    r"\[OK\] procchild COW read and private write succeeded",
    r"\[OK\] waitpid reaped procchild",
    r"\[OK\] VMCloneCow isolated parent and child writes cleanly",
    r"\[OK\] execl, execle, and execlp executed bootfs utilities",
    r"\[OK\] system ran /bin/sh -c and reported the exit status",
    r"\[OK\] popen/pclose reader and writer pipes verified",
    r"\[OK\] SIGKILL terminated the resumed child",
    r"\[OK\] CLOCK_MONOTONIC, CLOCK_REALTIME, and clock_nanosleep verified",
    r"\[OK\] POSIX timer_create/timer_settime fired [0-9]+ SIGUSR1 ticks",
    r"\[OK\] Base time\.h calendar, tzset/tzname, mktime, asctime/ctime,",
    r"\[OK\] pthreads FS\.base TLS, mutex, spinlock, barrier, rwlock, and "
    r"TSD verified",
    r"\[OK\] pthread_cond_clockwait and sem_wait/sem_clockwait verified",
    r"\[OK\] threads\.h call_once and tss verified",
    r"\[OK\] pthread_atfork LIFO prepare and FIFO parent/child verified",
    r"\[OK\] PTHREAD_MUTEX_ROBUST EOWNERDEAD and ENOTRECOVERABLE verified",
    r"\[OK\] named sem_open/sem_wait/sem_post/sem_close/sem_unlink",
    r"\[OK\] fork COW isolated parent and child",
    r"\[OK\] pipe2, dup3 O_CLOEXEC, and execve argv/envp/pipe verified",
    r"\[OK\] ppoll finite timeout and atomic sigmask EINTR verified",
    r"\[OK\] aio_read, aio_write, aio_suspend, and SIGEV_SIGNAL verified",
    r"\[OK\] aio_cancel, aio_suspend EAGAIN timeout, and aio_fsync "
    r"verified",
    r"\[OK\] lio_listio LIO_WAIT and LIO_NOWAIT batch verified",
    r"\[OK\] pthread_cancel woke cond_wait and ran cleanup with mutex "
    r"re-acquired",
    r"\[OK\] PTHREAD_CANCEL_DISABLE, testcancel, and LIFO cleanup "
    r"verified",
    r"\[OK\] cancellation points read, ppoll, sem_wait, and "
    r"clock_nanosleep verified",
    r"\[OK\] flockfile/ftrylockfile/funlockfile serialized concurrent "
    r"stdio",
    r"\[OK\] strlcpy, strlcat, reallocarray, and secure_getenv verified",
    r"\[OK\] getentropy\(32\) uniqueness and >256 EINVAL verified",
    r"\[OK\] <wchar\.h> wmem\*, wcs\*, wcsto\*, wcstoimax/wcstoumax, and "
    r"wcsftime verified",
    r"\[OK\] wcwidth and wcswidth UTF\-8 column widths verified",
    r"\[OK\] SHM shm_open/shm_unlink, ftruncate, and cross-process "
    r"MAP_SHARED verified",
    r"\[OK\] ML/MLR mlock, munlock, mlockall, and munlockall verified",
    r"\[OK\] isatty, /dev/tty, tcgetattr/tcsetattr, and speeds verified",
    r"\[OK\] canonical line discipline \(VERASE, VKILL, ICRNL, VEOF\) "
    r"verified",
    r"\[OK\] raw mode and multi-server ppoll \(TTY \+ pipe\) verified",
    r"\[OK\] Ring 3 PTY \(/dev/ptmx, /dev/pts/N\), ioctl, SIGWINCH, ISIG, "
    r"and POLLHUP verified",
    r"\[OK\] raw VMIN/VTIME timing \(4 cases, bare Esc, escape sequence\) "
    r"verified",
    r"\[OK\] IXON console write hold and release verified",
    r"\[OK\] cbreak ISIG SIGINT, ICRNL, and OPOST/ONLCR output verified",
    r"\[OK\] IXON, IXANY, and IXOFF flow control verified",
    r"\[OK\] OXTABS/TAB3 expansion and OPOST column tracking verified",
    r"\[OK\] raw hangup, EINTR safety, O_NONBLOCK, TCOFLUSH, VSUSP, and "
    r"cfmakeraw verified",
    r"\[OK\] buffered stdio fopen, fread/fwrite, fgets, ungetc, fseek, and "
    r"fdopen verified",
    r"\[OK\] setenv/unsetenv and execvp PATH lookup with environ "
    r"propagation verified",
    r"\[OK\] Base stdio scanf\*, getline/getdelim, dprintf, asprintf, "
    r"fmemopen, open_memstream, freopen, and fgetpos/fsetpos verified",
    r"\[OK\] Wide stdio fwide, fgetwc/fputwc/ungetwc, fwprintf/swprintf, "
    r"fwscanf/swscanf, and open_wmemstream verified",
    # Dynamic loader stage: PT_INTERP /boot/ld.so, SysV auxv, AAELF64
    # relocations, and the shared libc.so dynamic executable.
    r"\[OK\] dlsoctest PT_INTERP ld\.so, auxv, relocations, DT_INIT_ARRAY, "
    r"and LD_LIBRARY_PATH search verified",
    r"\[OK\] dynlibc stdio printf on shared libc\.so",
    r"\[OK\] dynlibc malloc, realloc, calloc, and free",
    r"\[OK\] dynlibc dlopen, dlsym, dlclose, and dlerror",
    r"\[OK\] dynlibc pthread join, mutex, and TLS errno isolation",
    r"\[OK\] dynlibc SIGUSR1 handler with errno preserved",
    r"\[OK\] dynlibc fork, execve re-exec, and waitpid",
    r"\[OK\] dynlibctest shared libc\.so stdio, malloc, pthreads, TLS "
    r"errno, signals, fork/execve, and dlopen verified",
    r"\[OK\] dynlibctest driver verified dynamic libc\.so handoff",
    r"\[OK\] lddtest ldd trace, LD_TRACE_LOADED_OBJECTS, pipe/file/PTY "
    r"stdout, and ldconfig symlinks verified",
    # Dynamically linked sh and bin/ utilities: the XCU shell test, the Base
    # headers and utilities test, TTY job control, and the cross-subsystem
    # stress test run the bootfs utilities against the shared libc.so.
    r"\[OK\] sh pipelines, redirections, and core utilities \(echo, cat, "
    r"ls, test\) verified",
    r"\[OK\] sh Issue 8 ANSI-C quoting, set -o pipefail, and built-ins",
    r"\[OK\] sh compound grammar, functions, expansions, heredocs, glob, "
    r"and trap verified",
    r"\[OK\] sh dot special builtin synopsis, operands, environment, "
    r"signals, and statuses verified",
    r"\[OK\] sh colon null builtin synopsis, expansion, streams, signals, "
    r"and status verified",
    r"\[OK\] sh alias builtin operands, options, quoting, environment, "
    r"streams, signals, and statuses verified",
    r"\[OK\] uname, endian\.h, sched_yield, and times verified",
    r"\[OK\] <dlfcn\.h> ET_DYN W\^X loader, relocations, dladdr, and "
    r"ctor/dtor verified",
    r"\[OK\] getent, nsswitch\.conf, and C/C\.UTF-8 locale verified",
    r"\[OK\] cat utility operands, stdin, and exit status verified",
    r"\[OK\] cat -u, diagnostics, environment, and signal defaults verified",
    r"\[OK\] basename utility operands, suffix, slashes, and exit status "
    r"verified",
    r"\[OK\] basename environment, streams, and signal defaults verified",
    r"\[OK\] dirname utility operands, slashes, and exit status verified",
    r"\[OK\] dirname environment, streams, and signal defaults verified",
    r"\[OK\] cmp utility operands, options, and exit status verified",
    r"\[OK\] cmp environment, streams, and signal defaults verified",
    r"\[OK\] cksum utility operands, stdin, and exit status verified",
    r"\[OK\] cksum environment, streams, and signal defaults verified",
    r"\[OK\] comm utility options, operands, and exit status verified",
    r"\[OK\] comm environment, streams, and signal defaults verified",
    r"\[OK\] cut utility options, operands, and exit status verified",
    r"\[OK\] cut environment, streams, and signal defaults verified",
    r"\[OK\] paste utility options, operands, and exit status verified",
    r"\[OK\] paste environment, streams, and signal defaults verified",
    r"\[OK\] tee utility options, operands, and exit status verified",
    r"\[OK\] tee environment, streams, and signal defaults verified",
    r"\[OK\] uniq utility options, operands, and exit status verified",
    r"\[OK\] uniq environment, streams, and signal defaults verified",
    r"\[OK\] env utility options, operands, and exit status verified",
    r"\[OK\] env environment, streams, and signal defaults verified",
    r"\[OK\] expand utility options, operands, and exit status verified",
    r"\[OK\] expand environment, streams, and signal defaults verified",
    r"\[OK\] false utility synopsis, operands, and exit status verified",
    r"\[OK\] false environment, streams, and signal defaults verified",
    r"\[OK\] head utility options, operands, and exit status verified",
    r"\[OK\] head environment, streams, and signal defaults verified",
    r"\[OK\] unexpand utility options, operands, and exit status verified",
    r"\[OK\] unexpand environment, streams, and signal defaults verified",
    r"\[OK\] wc utility options, operands, and exit status verified",
    r"\[OK\] wc environment, streams, and signal defaults verified",
    r"\[OK\] split utility options, operands, and exit status verified",
    r"\[OK\] split environment, streams, and signal defaults verified",
    r"\[OK\] tail utility options, counts, and operands verified",
    r"\[OK\] tail options, overrides, and error paths verified",
    r"\[OK\] tail follow mode on files, pipes, and FIFO verified",
    r"\[OK\] tail environment, streams, and signal defaults verified",
    r"\[OK\] tr translation, escapes, and classes verified",
    r"\[OK\] tr repeats, delete, and squeeze modes verified",
    r"\[OK\] tr complement and error paths verified",
    r"\[OK\] tr environment, streams, and signal defaults verified",
    r"\[OK\] uname utility options, operands, and exit status verified",
    r"\[OK\] uname environment, streams, and signal defaults verified",
    r"\[OK\] sleep synopsis, timing, and invalid operand errors verified",
    r"\[OK\] sleep environment, streams, and signal defaults verified",
    r"\[OK\] tsort utility options, operands, and graph semantics verified",
    r"\[OK\] tsort environment, streams, and signal defaults verified",
    r"\[OK\] true utility synopsis, operands, and exit status verified",
    r"\[OK\] true environment, streams, and signal defaults verified",
    r"\[OK\] tty utility PTY, options, operands, and exit status verified",
    r"\[OK\] tty environment, streams, and signal defaults verified",
    r"\[OK\] readlink utility targets, options, and exit status verified",
    r"\[OK\] readlink environment, streams, and signal defaults verified",
    r"\[OK\] realpath utility resolution, options, and exit status verified",
    r"\[OK\] realpath environment, streams, and signal defaults verified",
    r"\[OK\] rmdir utility operands, options, and exit status verified",
    r"\[OK\] rmdir environment, streams, and signal defaults verified",
    r"\[OK\] mkdir utility operands, options, and exit status verified",
    r"\[OK\] mkdir environment, streams, and signal defaults verified",
    r"\[OK\] mkfifo utility operands, options, and exit status verified",
    r"\[OK\] mkfifo environment, streams, and signal defaults verified",
    r"\[OK\] pathchk utility operands, options, and exit status verified",
    r"\[OK\] pathchk environment, streams, and signal defaults verified",
    r"\[OK\] logname utility output, options, and error paths verified",
    r"\[OK\] logname environment, streams, and signal defaults verified",
    r"\[OK\] setpgid, getpgid, setsid, waitpid\(-pgid\), and kill\(-pgid\)",
    r"\[OK\] TTY ISIG Ctrl-C SIGINT and tcgetpgrp/tcsetpgrp verified",
    r"\[OK\] Ring 3 core utilities \(mkdir, rm, cp, mv, uname, env, wc, "
    r"head\) verified",
    r"\[OK\] <sys/select\.h> select, pselect, multi-server FDs, and",
    r"\[OK\] cross-subsystem stress \(sh, VFS, pipes, TTY, sockets, SHM, "
    r"pthreads\) passed",
    r"\[OK\] zero PMM frame, FD, SHM, pipe, VFS, and socket handle leaks "
    r"verified",
    # Ring 3 BCM2711 EMMC2/SDHCI storage stack: the blkdrv backend registers
    # /dev/blk over the GIC-400 SPI 126 (INTID 158) pulse path, and the blktest
    # and ext2test verdicts close the storage and /mnt checks.
    r"\[OK\] blkdrv.*SDHCI ready: base=0x",
    r"\[OK\] blkdrv registered /dev/blk",
    r"\[OK\] unprivileged VMMapMMIO, DMAAlloc, and PCIConfig rejected with "
    r"EPERM",
    r"\[OK\] blktest /dev/blk sector read/write and hardware IRQ pulses "
    r"verified \(gen=[0-9]+ irqs=[0-9]+\)",
    r"\[OK\] vfsserv (formatted and mounted|mounted existing) ext2 on "
    r"/mnt",
    r"\[OK\] ext2test fsync error paths, ramfs, directory, and ext2 file "
    r"flush verified \(gen=[0-9]+\)",
    r"\[OK\] ext2test /mnt create, multi-block write/read, truncate, "
    r"rename, and unlink verified \(gen=[0-9]+\)",
)

_FATAL = re.compile(r"!!! kernel exception|!!! system halted|\bPANIC:")
_FAIL_LINE = re.compile(r"\[FAIL\]")


def build_test_dtb(out: Path, bootargs: str = "") -> None:
    """Build a minimal flat device tree blob for the raspi4b boot test.

    The blob carries a 2 GiB ``/memory@0`` node (QEMU patches it to the machine
    RAM), one ``/memreserve/`` entry, and one ``/reserved-memory`` child, plus
    an optional ``/chosen`` ``bootargs`` string for interactive runs. The
    ``/memreserve/`` list ends with the ``{0, 0}`` terminator entry of the DT
    specification.
    """

    def pad4(data: bytes) -> bytes:
        return data + b"\0" * (-len(data) % 4)

    strings = b""

    def string_offset(name: bytes) -> int:
        nonlocal strings
        off = strings.find(name)
        if off < 0:
            off = len(strings)
            strings += name + b"\0"
        return off

    fdt_begin_node, fdt_end_node, fdt_prop, fdt_end = 1, 2, 3, 9
    mem_rsv = [(0x3B400000, 0x100000), (0, 0)]
    struct_block = b""

    def prop(name: bytes, value: bytes) -> None:
        nonlocal struct_block
        struct_block += struct.pack(
            ">III", fdt_prop, len(value), string_offset(name)
        )
        struct_block += pad4(value)

    def begin_node(name: str) -> None:
        nonlocal struct_block
        struct_block += struct.pack(">I", fdt_begin_node)
        struct_block += pad4(name.encode() + b"\0")

    def end_node() -> None:
        nonlocal struct_block
        struct_block += struct.pack(">I", fdt_end_node)

    begin_node("")
    prop(b"#address-cells", struct.pack(">I", 2))
    prop(b"#size-cells", struct.pack(">I", 1))
    prop(b"compatible", b"raspberrypi,4-model-b\0brcm,bcm2711\0")
    if bootargs:
        begin_node("chosen")
        prop(b"bootargs", bootargs.encode() + b"\0")
        end_node()
    begin_node("cpus")
    prop(b"#address-cells", struct.pack(">I", 1))
    prop(b"#size-cells", struct.pack(">I", 0))
    for hw in range(4):
        begin_node(f"cpu@{hw}")
        prop(b"device_type", b"cpu\0")
        prop(b"reg", struct.pack(">I", hw))
        prop(b"enable-method", b"spin-table\0")
        prop(b"cpu-release-addr", struct.pack(">II", 0, 0xD8 + 8 * hw))
        prop(b"status", b"okay\0")
        end_node()
    end_node()
    begin_node("memory@0")
    prop(b"device_type", b"memory\0")
    prop(b"reg", struct.pack(">III", 0, 0, 0x80000000))
    end_node()
    begin_node("reserved-memory")
    prop(b"compatible", b"simple-bus\0")
    begin_node("cma@3a000000")
    prop(b"compatible", b"shared-dma-pool\0")
    prop(b"reg", struct.pack(">III", 0, 0x3A000000, 0x02000000))
    prop(b"no-map", b"")
    end_node()
    end_node()
    struct_block += struct.pack(">I", fdt_end)
    struct_block = pad4(struct_block)

    header_size = 40
    off_mem_rsvmap = header_size
    off_struct = off_mem_rsvmap + 16 * len(mem_rsv)
    off_strings = off_struct + len(struct_block)
    totalsize = off_strings + len(strings)
    header = struct.pack(
        ">10I",
        0xD00DFEED,
        totalsize,
        off_struct,
        off_strings,
        off_mem_rsvmap,
        17,
        16,
        0,
        len(strings),
        len(struct_block),
    )
    blob = header + b"".join(
        struct.pack(">QQ", base, size) for base, size in mem_rsv
    )
    blob += struct_block + strings
    out.write_bytes(blob)


def run_qemu(
    qemu: str,
    kernel_img: Path,
    dtb: Path,
    boot_tar: Path,
    timeout: float,
    expectations: tuple[str, ...] = EXPECTATIONS,
    fail_on_fail: bool = False,
    dump_only: bool = False,
    blk_img: Path | None = None,
    extra_args: list[str] | None = None,
) -> tuple[bool, bool, bool, int, list[str]]:
    """Run QEMU until expectations match, a fault hits, or timeout expires.

    Returns (all_matched, fatal_seen, fail_seen, next_expected_idx, lines).
    """
    cmd = [
        qemu,
        "-M",
        "raspi4b",
        "-kernel",
        str(kernel_img),
        "-dtb",
        str(dtb),
        "-initrd",
        str(boot_tar),
        "-serial",
        "stdio",
        "-display",
        "none",
        "-no-reboot",
    ]
    if blk_img is not None:
        # The raspi4b model wires -drive if=sd to the BCM2711 SD card slot
        # served by the EMMC/EMMC2 SDHCI windows.
        cmd.extend(["-drive", f"file={blk_img},if=sd,format=raw"])
    if extra_args:
        cmd.extend(extra_args)
    proc = subprocess.Popen(
        cmd,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        stdin=subprocess.DEVNULL,
        text=True,
        errors="replace",
    )
    compiled = [] if dump_only else [re.compile(pat) for pat in expectations]
    out: list[str] = []
    # Unordered match bitmap: under 4-core SMP the server startup verdicts
    # interleave, so expectation order carries no meaning (the x86-64 runner
    # matches the same way).
    matched = [False] * len(compiled)
    state = {"fatal": False, "fail": False}
    done = threading.Event()

    def reader() -> None:
        assert proc.stdout is not None
        try:
            for line in proc.stdout:
                out.append(line)
                if _FATAL.search(line):
                    state["fatal"] = True
                    done.set()
                    return
                if fail_on_fail and _FAIL_LINE.search(line):
                    state["fail"] = True
                    done.set()
                    return
                if dump_only:
                    continue
                for idx, cre in enumerate(compiled):
                    if not matched[idx] and cre.search(line):
                        matched[idx] = True
                        break
                if matched and all(matched):
                    done.set()
                    return
        except (ValueError, OSError):
            pass

    thread = threading.Thread(target=reader, daemon=True)
    thread.start()

    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if done.is_set() or proc.poll() is not None:
            break
        time.sleep(0.05)

    if proc.poll() is None:
        proc.send_signal(signal.SIGTERM)
        try:
            proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait(timeout=5)

    thread.join(timeout=2)
    matched_all = (
        (dump_only or all(matched)) and not state["fatal"] and not state["fail"]
    )
    missing = next((i for i, m in enumerate(matched) if not m), len(compiled))
    return (
        matched_all,
        bool(state["fatal"]),
        bool(state["fail"]),
        missing,
        out,
    )


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--kernel", default="build/arm64/kernel.elf")
    ap.add_argument("--boot-tar", default="build/arm64/boot.tar")
    ap.add_argument("--qemu", default="qemu-system-aarch64")
    ap.add_argument("--objcopy", default="llvm-objcopy")
    ap.add_argument("--timeout", type=float, default=600.0)
    ap.add_argument(
        "-v",
        "--verbose",
        action="store_true",
        help="Print full captured PL011 serial output even on success.",
    )
    ap.add_argument(
        "--expect",
        action="append",
        default=[],
        help="Override expectations with one or more ordered regexes.",
    )
    ap.add_argument(
        "--fail-on-fail",
        action="store_true",
        help="Stop and fail immediately when a [FAIL] line appears.",
    )
    ap.add_argument(
        "--dump",
        type=float,
        default=0.0,
        metavar="SEC",
        help="Run for SEC seconds (or until fault) and print raw serial log.",
    )
    ap.add_argument(
        "--write-dtb",
        type=Path,
        default=None,
        metavar="PATH",
        help="Write the test DTB to PATH and exit without booting QEMU.",
    )
    ap.add_argument(
        "--bootargs",
        default="",
        help="Kernel bootargs string for the /chosen bootargs property.",
    )
    ap.add_argument(
        "--blk-img",
        default="build/arm64/test-blk.img",
        help="SD card image for the EMMC2/SDHCI blkdrv backend"
        " ('none' boots without a disk).",
    )
    ap.add_argument(
        "--qemu-arg",
        action="append",
        default=[],
        dest="qemu_args",
        help="Extra QEMU command-line argument (repeatable).",
    )
    args, _ = ap.parse_known_args()

    if args.write_dtb:
        build_test_dtb(args.write_dtb, bootargs=args.bootargs)
        print(f"[OK] boot.arm64 wrote DTB {args.write_dtb}")
        return 0

    kernel = Path(args.kernel)
    if not kernel.is_file():
        print(f"[FAIL] boot.arm64 missing kernel {kernel}")
        return 1

    boot_tar = Path(args.boot_tar)
    if not boot_tar.is_file():
        print(f"[FAIL] boot.arm64 missing boot.tar {boot_tar}")
        return 1

    kernel_img = kernel.with_name("kernel8.img")
    dtb = kernel.with_name("test-arm64-boot.dtb")
    try:
        subprocess.run(
            [args.objcopy, "-O", "binary", str(kernel), str(kernel_img)],
            check=True,
            capture_output=True,
            text=True,
        )
        build_test_dtb(dtb)
    except (OSError, subprocess.CalledProcessError) as exc:
        print(f"[FAIL] boot.arm64 image preparation failed: {exc}")
        return 1

    dump_only = args.dump > 0.0
    timeout = args.dump if dump_only else args.timeout
    expectations = tuple(args.expect) if args.expect else EXPECTATIONS
    # The netserv arm64 backend enumerates the QEMU usb-net CDC device on the
    # DWC2 root port; every boot test attaches one SLIRP-backed instance. The
    # explicit port=1 claim keeps QEMU from chaining a virtual hub behind the
    # single root port, matching the direct root-port wiring of real hardware.
    qemu_args = [
        "-netdev",
        "user,id=net0",
        "-device",
        "usb-net,port=1,netdev=net0",
    ] + args.qemu_args
    blk_img = None
    if args.blk_img != "none":
        blk_path = Path(args.blk_img)
        if not blk_path.exists():
            blk_path.parent.mkdir(parents=True, exist_ok=True)
            blk_path.write_bytes(b"\x00" * (2 * 1024 * 1024))
        blk_img = blk_path
    ok, fatal, fail_seen, cursor, lines = run_qemu(
        args.qemu,
        kernel_img,
        dtb,
        boot_tar,
        timeout,
        expectations=expectations,
        fail_on_fail=args.fail_on_fail,
        dump_only=dump_only,
        blk_img=blk_img,
        extra_args=qemu_args,
    )
    joined = "".join(lines)
    fatal_match = _FATAL.search(joined)
    if fatal or fatal_match:
        detail = ""
        if fatal_match:
            line_start = joined.rfind("\n", 0, fatal_match.start()) + 1
            line_end = joined.find("\n", fatal_match.end())
            if line_end < 0:
                line_end = len(joined)
            detail = f": {joined[line_start:line_end].strip()}"
        print(f"[FAIL] boot.arm64 fatal serial output{detail}")
        print(joined)
        return 1

    if fail_seen:
        print("[FAIL] boot.arm64 [FAIL] line seen on serial output")
        print(joined)
        return 1

    if dump_only:
        print(joined, end="")
        return 0

    if not ok:
        pattern = expectations[min(cursor, len(expectations) - 1)]
        print(f"[FAIL] boot.arm64 expectation not met: {pattern}")
        print(joined)
        return 1

    if args.verbose:
        print(joined, end="")
    print("[OK] boot.arm64 raspi4b boot and serial output verified")
    return 0


if __name__ == "__main__":
    sys.exit(main())
