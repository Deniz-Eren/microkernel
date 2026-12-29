# Verification — LIBC

Domain `LIBC`: Verification items for the freestanding Ring 3 C17 library,
POSIX.1-2024 header rules, and thread-local `errno`.

```{ver} Test of freestanding libc build and Ring 3 operation
:id: VER_LIBC_0001
:status: active
:tags: integration
:verifies: SYS_LIBC_0001, SWR_LIBC_0001

The four-step Clang `-ffreestanding -Wall -Wextra -Werror` build compiles
`libc`. The QEMU test harness `tests/test_runner.py` then starts `sysproc`,
`ipcserv`, `ipccli`, and `sigtest` ({need}`SYS_LIBC_0001`,
{need}`SWR_LIBC_0001`).
```

```{ver} Test of POSIX.1-2024 header matrix and namespace rules
:id: VER_LIBC_0002
:status: active
:tags: unit
:verifies: SWR_LIBC_0002, SWR_LIBC_0003

CTest `posix.headers` starts `PosixHeaderMatrixTests` in
`tests/posix/test_headers.py`. This test compiles each Issue 8 header
independently with `-std=c17 -D_POSIX_C_SOURCE=202405L` and
`-D_XOPEN_SOURCE=800`. It also does a check of `_POSIX_VERSION`, `<unistd.h>`
namespace rules, and `<errno.h>` constants ({need}`SWR_LIBC_0002`,
{need}`SWR_LIBC_0003`).
```

```{ver} Test of thread-local errno in QEMU
:id: VER_LIBC_0003
:status: active
:tags: integration
:verifies: SWR_LIBC_0003

The QEMU test harness `tests/test_runner.py` starts `tests/sigtest/main.c`. This
test makes sure that `errno` starts at `0`, sets `EBADF` on an incorrect
`write`, stays unchanged on success, and stays isolated across threads
({need}`SWR_LIBC_0003`).
```

```{ver} Test of POSIX.1-2024 thread cancellation points and stdio stream locks
:id: VER_LIBC_0004
:status: active
:tags: integration
:verifies: SWR_LIBC_0004

The QEMU test harness `tests/test_runner.py` starts `canceltest`. This test does
a check of `pthread_cancel` on `pthread_cond_wait`, `read`, `ppoll`, `sem_wait`,
and `clock_nanosleep`, LIFO `pthread_cleanup` handlers, and recursive
`flockfile` calls. CTest `posix.headers` does a check of `<pthread.h>` and
`<stdio.h>` ({need}`SWR_LIBC_0004`).
```

```{ver} Test of POSIX.1-2024 Base functions and C17 headers
:id: VER_LIBC_0005
:status: active
:tags: integration
:verifies: SWR_LIBC_0005

The QEMU test harness `tests/test_runner.py` starts `libctest`. This test does a
check of `strlcpy`, `strlcat`, `reallocarray`, `secure_getenv`, `getentropy`,
`<stdatomic.h>`, `<stdalign.h>`, and `<uchar.h>`. CTest `posix.headers` and
`posix.async_signal_safe` compile the headers independently and do a check of
`getentropy` safety ({need}`SWR_LIBC_0005`).
```

```{ver} Test of buffered stdio, env, execvp, and core C17 headers in QEMU
:id: VER_LIBC_0006
:status: active
:tags: integration
:verifies: SWR_LIBC_0007

The QEMU test harness `tests/test_runner.py` starts `stdiotest`. This test does
a check of buffered `fopen`, `fdopen`, `fread`, `fwrite`, `fgets`, `ungetc`,
`fseeko`, and `ftello` on `tmpfs` and `bootfs`. It also does a check of
`setenv`, `unsetenv`, `execvp` `PATH` lookup, `<ctype.h>`, `<strings.h>`,
`<inttypes.h>`, `<limits.h>`, `<assert.h>`, `strdup`, `strstr`, and `strerror`.
CTest `posix.headers`, `posix.symbol_diff`, and `posix.async_signal_safe` do a
check of header rules and `execv` safety ({need}`SWR_LIBC_0007`).
```

```{ver} Test of Ring 3 POSIX.1-2024 XCU shell and core utilities in QEMU
:id: VER_LIBC_0007
:status: active
:tags: integration
:verifies: SWR_LIBC_0006

The QEMU test harness `tests/test_runner.py` starts `shtest`. This test starts
`/boot/sh -c` to do a check of pipelines, redirections, `echo`, `cat`, `ls`,
`true`, `false`, and `test`. It also does a check of `$'...'` syntax, `set -o
pipefail`, built-in commands, and `read -d` with special and NUL delimiters
({need}`SWR_LIBC_0006`).
```

```{ver} Test of more POSIX.1-2024 Base headers and C utilities in QEMU
:id: VER_LIBC_0008
:status: active
:tags: integration
:verifies: SWR_LIBC_0008

The QEMU test harness `tests/test_runner.py` starts `utilstest`
(`tests/utilstest/test_utils.c`). This test does a check of `uname`,
`<endian.h>`, `sched_yield`, `times`, `setjmp`, `sigsetjmp`, `fnmatch`, and
`atexit`. It also does a check of `qsort`, `bsearch`, `strtol`, `strtoul`,
`getopt`, `alarm`, `rename`, `renameat`, and `realpath`. CTest compatibility
gates 1 to 3 do a check of all 42 Base headers and async-signal-safety
({need}`SWR_LIBC_0008`).
```

```{ver} Test of POSIX.1-2024 <fenv.h> and <math.h> with FMA in QEMU
:id: VER_LIBC_0009
:status: active
:tags: integration
:verifies: SWR_LIBC_0009

The QEMU test harness `tests/test_runner.py` starts `mathtest`
(`tests/mathtest/test_math.c`). This test does a check of `MXCSR` modes and
error indicators, IEEE-754 categories, and hardware `FMA` (`sqrt`, `cbrt`,
`hypot`). It also does a check of `exp`, `log`, `pow`, `erf`, `erfc`, `tgamma`,
and trigonometric and hyperbolic functions. CTest compatibility gates 1 and 2
compile the headers independently and make sure that the library exports Base
and CX symbols ({need}`SWR_LIBC_0009`).
```

```{ver} Test of Base <stdio.h>, <stdlib.h>, <string.h>, and <time.h>
:id: VER_LIBC_0010
:status: active
:tags: integration
:verifies: SWR_LIBC_0010

The QEMU test harness `tests/test_runner.py` starts `stdiotest`
(`tests/stdiotest/test_stdio.c`) and `timetest` (`tests/timetest/main.c`). These
tests do a check of `scanf*`, `getline`, `getdelim`, `dprintf*`, `asprintf*`,
`fmemopen`, `open_memstream`, `freopen`, `fgetpos`, and `fsetpos`. They also do
a check of `strtod*`, `aligned_alloc`, `quick_exit`, `at_quick_exit`, `div*`,
`rand`, `srand`, `qsort_r`, `getsubopt`, `stpcpy`, `stpncpy`, `memmem`,
`strerror_r`, and `<time.h>` calendar functions. CTest compatibility gates 1 to
3 compile the headers independently and do a check of Base and CX symbols and
async-signal-safety ({need}`SWR_LIBC_0010`).
```

```{ver} Test of ISO C17 and POSIX.1-2024 <complex.h> and <tgmath.h> in QEMU
:id: VER_LIBC_0011
:status: active
:tags: integration
:verifies: SWR_LIBC_0011

The QEMU test harness `tests/test_runner.py` starts `mathtest`
(`tests/mathtest/test_math.c`). This test does a check of `<complex.h>` math,
`cabs*`, `carg*`, `conj*`, `cproj*`, `csqrt*`, `cexp*`, `clog*`, and `cpow*`. It
also does a check of trigonometric and hyperbolic functions and `<tgmath.h>`
`_Generic` type dispatch. CTest compatibility gates 1 and 2 compile the headers
independently and do a check of all 69 Base and CX symbols
({need}`SWR_LIBC_0011`).
```

```{ver} Test of Base futimens, utimensat, lgamma*, tzset, and tzname in QEMU
:id: VER_LIBC_0012
:status: active
:tags: integration
:verifies: SWR_LIBC_0012

The QEMU test harness `tests/test_runner.py` starts `vfstest`
(`tests/vfstest/test_vfs.c`), `mathtest` (`tests/mathtest/test_math.c`), and
`timetest` (`tests/timetest/main.c`). These tests do a check of `futimens`,
`utimensat` (`UTIME_NOW`, `UTIME_OMIT`, `AT_SYMLINK_NOFOLLOW`, `EROFS`),
`lgamma*` values and poles, `tzset`, and `tzname`. CTest compatibility gates 1
to 3 compile the headers independently and do a check of XSI boundaries, Base
symbols, and async-signal-safety ({need}`SWR_LIBC_0012`).
```

```{ver} Test of <locale.h>, *_l helpers, multibyte, and wchar and wctype
:id: VER_LIBC_0013
:status: active
:tags: integration
:verifies: SWR_LIBC_0013

The QEMU test harness `tests/test_runner.py` starts `libctest`
(`tests/libctest/test_libc_issue8.c`). This test does a check of `C` and
`C.UTF-8` locales, thread-local `uselocale`, `getlocalename_l`, `*_l` helpers,
and UTF-8 multibyte conversions. It also does a check of `<wctype.h>`, `wmem*`,
`wcs*`, `wcsto*`, and `wcsftime`. CTest compatibility gates 1 to 3 compile the
headers independently and do a check of Base symbols and async-signal-safety
({need}`SWR_LIBC_0013`).
```

```{ver} Test of wide-oriented FILE I/O, *wprintf, *wscanf, and open_wmemstream
:id: VER_LIBC_0014
:status: active
:tags: integration
:verifies: SWR_LIBC_0014

The QEMU test harness `tests/test_runner.py` starts `stdiotest`
(`tests/stdiotest/test_stdio.c`). This test does a check of `fwide`, `fgetwc`,
`fputwc`, `ungetwc`, `fgetws`, `fputws`, `fwprintf`, `swprintf`, and `vswprintf`
(with `EOVERFLOW`). It also does a check of `fwscanf`, `swscanf`, `vswscanf`,
and `open_wmemstream`. CTest compatibility gates 1 and 2 compile `<wchar.h>`
independently and do a check of all 23 Base symbols ({need}`SWR_LIBC_0014`).
```

```{ver} Test of <regex.h>, <glob.h>, <wordexp.h>, <tar.h>, and <cpio.h>
:id: VER_LIBC_0015
:status: active
:tags: integration
:verifies: SWR_LIBC_0015

The QEMU test harness `tests/test_runner.py` starts `utilstest`
(`tests/utilstest/test_utils.c`). This test does a check of BRE and ERE regular
expressions, `glob` options and sort sequence, `wordexp` expansions and error
codes, and `<tar.h>` and `<cpio.h>` constants. CTest compatibility gates 1 and 2
compile the headers independently and do a check of all eight Base symbols
({need}`SWR_LIBC_0015`).
```

```{ver} Test of i18n headers, message catalogs, iconv, and i18n CLI utilities
:id: VER_LIBC_0016
:status: active
:tags: integration
:verifies: SWR_LIBC_0016

The QEMU test harness `tests/test_runner.py` starts `utilstest`
(`tests/utilstest/test_utils.c`). This test does a check of `nl_langinfo*`,
`strfmon*`, `iconv` conversions, `gencat` with `catopen` and `catgets`, and
`msgfmt` with `<libintl.h>` plural rules. It also does a check of the `locale`,
`localedef`, `iconv`, `gettext`, and `ngettext` utilities. CTest compatibility
gates 1 and 2 do a check of all five headers, 25 interfaces, and seven utilities
({need}`SWR_LIBC_0016`).
```

```{ver} Test of Ring 3 ELF64 ET_DYN dynamic load and <dlfcn.h>
:id: VER_LIBC_0017
:status: active
:tags: integration
:verifies: SWR_LIBC_0017

The QEMU test harness `tests/test_runner.py` starts `utilstest`
(`tests/utilstest/test_utils.c`) with the shared object `libdltest.so`
(`tests/utilstest/dlplugin.c`). This test does a check of `dlopen`, W^X
`mprotect` operation, relocations, host `libc` calls, `dlsym`, `dladdr`,
`dlerror`, open counts, and constructors and destructors. CTest compatibility
gates 1 and 2 do a check of `<dlfcn.h>` rules and all five Base symbols
({need}`SWR_LIBC_0017`).
```

```{ver} Test of POSIX.1-2024 XCU shell compound grammar and built-ins
:id: VER_LIBC_0018
:status: active
:tags: integration
:verifies: SWR_LIBC_0018

The QEMU test harness `tests/test_runner.py` starts `shtest`
(`tests/shtest/test_sh.c`). This test does a check of `if`, `for`, `while`,
`until`, `case`, subshells, `{ ... }` groups, functions, `$(...)`, and
`$((...))`. It also does a check of parameter expansions, here-documents,
`<glob.h>` patterns, `trap`, and all standard built-in commands. Compatibility
gate 2 does a check of all seven new Base built-in utilities
({need}`SWR_LIBC_0018`).
```

```{ver} Test of XCU utilities grep, sed, find, xargs, expr, and printf
:id: VER_LIBC_0019
:status: active
:tags: integration
:verifies: SWR_LIBC_0019

The QEMU test harness `tests/test_runner.py` starts `shtest`
(`tests/shtest/test_sh.c`). This test does a check of `grep` (`-E`, `-F`, `-i`,
`-n`, `-v`, `-c`, `-q`), `sed` (`-E`, `s///`, `\1`, `y///`, `$`), `find`
(`-print0`, `-exec`), `xargs` (`-0`, `-n`, `-I`), `expr`, and `printf`.
Compatibility gate 2 does a check of all six Base utilities
({need}`SWR_LIBC_0019`).
```

```{ver} Test of network Base headers, AF_INET and AF_INET6 sockets, and netdb
:id: VER_LIBC_0020
:status: active
:tags: integration
:verifies: SWR_LIBC_0020

The QEMU test harness `tests/test_runner.py` starts `nettest`
(`tests/nettest/test_net.c`). This test does a check of `hton*`, `ntoh*`,
`inet_*`, `if_*`, `getaddrinfo`, `getnameinfo`, `gai_strerror`, and `get*ent`.
It also does a check of `AF_INET` and `AF_INET6` sockets, `sendmsg`, `recvmsg`,
`sockatmark`, and multi-server `select`. CTest compatibility gates 1 to 3 do a
check of all 70 Base headers, 1037 Base interfaces, async-signal-safety, and
cancellation points ({need}`SWR_LIBC_0020`).
```

```{ver} Test of XCU sort, uniq, cut, tr, tail, tee, paste, join, and cksum
:id: VER_LIBC_0021
:status: active
:tags: integration
:verifies: SWR_LIBC_0021

The QEMU test harness `tests/test_runner.py` starts `shtest`
(`tests/shtest/test_sh.c`). This test does a check of `sort` (`-t`, `-k`, `-n`,
`-u`, `-c`), `uniq` (`-c`), `cut` (`-d`, `-f`, `-s`, `-c`), and `tr` (character
classes, `-d`, `-s`). It also does a check of `tail` (`-n`, `+N`, `-c`), `tee`,
`paste` (`-s`, `-d`), `join` (`-a`, `-e`, `-o`), and `cksum` CRC-32 values.
Compatibility gate 2 does a check of all nine Base utilities
({need}`SWR_LIBC_0021`).
```

```{ver} Test of XCU diff, cmp, comm, and patch utilities
:id: VER_LIBC_0022
:status: active
:tags: integration
:verifies: SWR_LIBC_0022

The QEMU test harness `tests/test_runner.py` starts `shtest`
(`tests/shtest/test_sh.c`). This test does a check of `cmp` (`-s`), `comm`
(`-12`, `-23`, `-13`), and `diff` and `patch` across unified (`-u`), usual,
context (`-c`), and `-R` formats. Compatibility gate 2 does a check of all four
Base utilities ({need}`SWR_LIBC_0022`).
```

```{ver} Test of XCU pax archive utility (ustar, cpio, -s, and -rw copy mode)
:id: VER_LIBC_0023
:status: active
:tags: integration
:verifies: SWR_LIBC_0023

The QEMU test harness `tests/test_runner.py` starts `shtest`
(`tests/shtest/test_sh.c`). This test makes sure that `pax` makes and reads
`ustar` and `cpio` archives and keeps symlinks. It also does a check of `-s`
regex path changes and `-rw` copy mode. Compatibility gate 2 does a check of the
Base `pax` utility ({need}`SWR_LIBC_0023`).
```

```{ver} Test of XCU split, format, and file-check utilities
:id: VER_LIBC_0024
:status: active
:tags: integration
:verifies: SWR_LIBC_0024

The QEMU test harness `tests/test_runner.py` starts `shtest`
(`tests/shtest/test_sh.c`). This test does a check of `split`, `csplit`, `fold`,
`expand`, `unexpand`, `strings`, `tsort`, `file`, and `pr`. Compatibility gate 2
does a check of all nine Base utilities ({need}`SWR_LIBC_0024`).
```

```{ver} Test of XCU awk language and ed line editor
:id: VER_LIBC_0025
:status: active
:tags: integration
:verifies: SWR_LIBC_0025

The QEMU test harness `tests/test_runner.py` starts `shtest`
(`tests/shtest/test_sh.c`). This test does a check of `awk` field division,
associative arrays, user functions, `<regex.h>`, and `<math.h>`. It also does a
check of `ed` text changes, `g//s`, `u`, and file writes. Compatibility gate 2
does a check of the two Base utilities ({need}`SWR_LIBC_0025`).
```

```{ver} Test of XCU bc calculator and m4 macro processor
:id: VER_LIBC_0026
:status: active
:tags: integration
:verifies: SWR_LIBC_0026

The QEMU test harness `tests/test_runner.py` starts `shtest`
(`tests/shtest/test_sh.c`). This test does a check of `bc` large-precision math,
`scale`, `sqrt`, `obase`, recursive functions, and `-l` math. It also does a
check of `m4` macros, `eval`, `translit`, and diversions. Compatibility gate 2
does a check of the two Base utilities ({need}`SWR_LIBC_0026`).
```

```{ver} Test of XCU encode, logger, terminal, and user utilities
:id: VER_LIBC_0027
:status: active
:tags: integration
:verifies: SWR_LIBC_0027

The QEMU test harness `tests/test_runner.py` starts `shtest`
(`tests/shtest/test_sh.c`). This test does a check of `uuencode` and `uudecode`
(historical and base64), `logger`, `tput`, `tabs`, `mesg`, `write`, and
`newgrp`. Compatibility gate 2 does a check of all eight Base utilities
({need}`SWR_LIBC_0027`).
```

```{ver} Test of XCU at, batch, crontab, lp, and mailx utilities
:id: VER_LIBC_0028
:status: active
:tags: integration
:verifies: SWR_LIBC_0028

The QEMU test harness `tests/test_runner.py` starts `shtest`
(`tests/shtest/test_sh.c`). This test does a check of `at` and `batch` task
queues, `crontab` checks and output, `lp` print queues, and `mailx` send, read,
and remove tasks. Compatibility gate 2 does a check of all 108 Base utilities
({need}`SWR_LIBC_0028`).
```

```{ver} Test of XSI syslog, crypt, time, uio, and OpenSSH libc interfaces
:id: VER_LIBC_0029
:status: active
:tags: integration
:verifies: SWR_LIBC_0029

`utilstest` (`tests/utilstest/test_utils.c`) does a check of `<syslog.h>`,
`crypt`, `gettimeofday`, `utimes`, `futimes`, `readv`, `writev`, and
`getrusage`. It also does a check of `pw` and `gr` iterators, `setresuid`,
`setresgid`, `getgrouplist`, `initgroups`, and `chroot`. Compatibility gate 1
(`tests/posix/test_headers.py`) compiles the headers independently and does a
check of namespace rules ({need}`SWR_LIBC_0029`).
```

```{ver} Test of Ring 3 sysroot zlib in QEMU
:id: VER_LIBC_0030
:status: active
:tags: integration
:verifies: SWR_LIBC_0030

The QEMU test harness `tests/test_runner.py` starts `zlibtest`
(`tests/zlibtest/test_zlib.c`) linked to shared sysroot `libz.so.1`. The
`tests/test_runner.py --arch arm64` harness starts the same test on QEMU `-M
raspi4b`. This test does a check of `zlibVersion`, `crc32` and `adler32` values,
`compress2`, `uncompress`, and corrupt-data errors. It also does a check of
stream zlib and gzip `deflate` and `inflate`, and `gzopen`, `gzwrite`, and
`gzread` on `/tmp`. The `libc.zlib` CTest checks the shared library ELF ABI and
packaging ({need}`SWR_LIBC_0030`).
```

```{ver} Test of Ring 3 sysroot OpenSSL in QEMU
:id: VER_LIBC_0031
:status: active
:tags: integration
:verifies: SWR_LIBC_0031

The QEMU test harness `tests/test_runner.py` starts `openssltest`
(`tests/openssltest/test_openssl.c`) linked to shared sysroot `libssl.so.3` and
`libcrypto.so.3`. The `tests/test_runner.py --arch arm64` harness starts the
same test on QEMU `-M raspi4b`. This test does a check of `RAND_bytes`, SHA-256,
AES-256-GCM, RSA-2048, ECDSA P-256, Ed25519, X.509 certificates, and a TLS 1.3
handshake on memory BIO pairs. The `libc.openssl` CTest checks the shared
library ELF ABI and packaging ({need}`SWR_LIBC_0031`).
```

```{ver} Test of the Ring 3 dynamic linker /boot/ld.so in QEMU
:id: VER_LIBC_0032
:status: active
:tags: integration
:verifies: SWR_LIBC_0032

The QEMU test harness starts `dlsoctest` on `x86-64` and `arm64`. This test
makes a copy of `libmtest_alt.so` (value 2) to `/tmp/libs/libmtest.so` and
starts `dlsoctest_dyn` with and without `LD_LIBRARY_PATH=/tmp/libs`. The dynamic
executable does a check of `LD_LIBRARY_PATH` priority before `/boot`, the
machine `ABS64`, `GLOB_DAT`, and `JUMP_SLOT` relocations, data symbols, and
`DT_INIT_ARRAY` constructors ({need}`SWR_LIBC_0032`).
```

```{ver} Test of the shared libc.so dynamic executable in QEMU
:id: VER_LIBC_0033
:status: active
:tags: integration
:verifies: SWR_LIBC_0033

The QEMU test harness starts `dynlibctest`, which starts the `ET_DYN` PIE
executable `dynlibctest_dyn` linked to `libc.so` with `PT_INTERP=/boot/ld.so`.
This executable does a check of `printf`, `snprintf`, `malloc`, `realloc`,
`calloc`, and `free`. It does a check of `dlopen`, `dlsym`, `dlclose`, and
`dlerror` for `libdldyn.so` through `ld.so`. It also does a check of
`pthread_join` with mutexes, thread-local `errno`, and a `SIGUSR1` handler that
keeps `errno` across the signal frame. It makes sure that `fork`, `execve`, and
`waitpid` operate correctly ({need}`SWR_LIBC_0033`).
```

```{ver} Test of the shared sysroot zlib dynamic executable in QEMU
:id: VER_LIBC_0034
:status: active
:tags: integration
:verifies: SWR_LIBC_0034

The QEMU test harness starts `zlibtest` as an `ET_DYN` PIE linked to `libz.so.1`
and `libc.so` with `PT_INTERP=/boot/ld.so`. The harness starts the test on
`x86-64` and on `arm64` QEMU `-M raspi4b`. The interpreter loads `libz.so.1`
from the boot image and resolves its `libc` symbols. This test does a check of
`zlibVersion`, `crc32` and `adler32` values, `compress2`, `uncompress`, stream
zlib and gzip `deflate` and `inflate`, `gzopen`, `gzwrite`, and `gzread`
({need}`SWR_LIBC_0034`).
```

```{ver} Test of the shared sysroot OpenSSL dynamic executable in QEMU
:id: VER_LIBC_0035
:status: active
:tags: integration
:verifies: SWR_LIBC_0035

The QEMU test harness starts `openssltest` as an `ET_DYN` PIE linked to
`libssl.so.3`, `libcrypto.so.3`, and `libc.so` with `PT_INTERP=/boot/ld.so`. The
harness starts the test on `x86-64` and on `arm64` QEMU `-M raspi4b`. The
interpreter loads both shared libraries from the boot image and resolves their
`libc` symbols. This test does a check of `RAND_bytes`, SHA-256, AES-256-GCM,
RSA-2048, ECDSA P-256, Ed25519, X.509 certificates, and a TLS 1.3 handshake on
memory BIO pairs ({need}`SWR_LIBC_0035`).
```

```{ver} Test of the ldd trace mode of /boot/ld.so in QEMU
:id: VER_LIBC_0036
:status: active
:tags: integration
:verifies: SWR_LIBC_0036

The QEMU test harness starts `lddtest` (`tests/lddtest/test_ldd.c` on `x86-64`,
`tests/lddtest/test_ldd_arm64.c` on `arm64`). This test does a check of the
`/usr/bin/ldd` symlink and captures `/boot/ldd` output over pipes, VFS files,
and a PTY. The `x86-64` driver traces `/boot/zlibtest`, `/boot/openssltest`, and
`/boot/sshd`. The `arm64` driver traces `/boot/dlsoctest_dyn`. Both drivers
start the traced image with `LD_TRACE_LOADED_OBJECTS=1` and make sure that the
loader writes `DT_NEEDED` libraries to `fd 1`. The loader must exit 0 without
starting `main` ({need}`SWR_LIBC_0036`).
```

```{ver} Test of native /usr/sbin/ldconfig in QEMU
:id: VER_LIBC_0037
:status: active
:tags: integration
:verifies: SWR_LIBC_0037

The QEMU test harness starts `lddtest` (`tests/lddtest/test_ldd.c` on `x86-64`,
`tests/lddtest/test_ldd_arm64.c` on `arm64`). This test does a check of
`/usr/sbin/ldconfig` and starts `/boot/ldconfig` on `/etc/ld.so.conf` defaults
and a temporary directory. It makes sure that `ldconfig` reads `DT_SONAME`,
makes the missing symbolic link, and exits 0 ({need}`SWR_LIBC_0037`).
```

```{ver} Test of /usr/bin/getent, /etc/nsswitch.conf, and C.UTF-8 locale in QEMU
:id: VER_LIBC_0038
:status: active
:tags: integration
:verifies: SWR_LIBC_0038

The QEMU test harness starts `utilstest` (`tests/utilstest/test_utils.c`). This
test does a check of `libc` NSS lookups, enumeration, and the `/usr/bin/getent`
symlink. It captures `/usr/bin/getent` output over pipes for lookups and full
tables. It reads `/etc/nsswitch.conf` and does a check of `setlocale` and
`nl_langinfo` with `C` and `C.UTF-8` in `libc.a` and `libc.so`
({need}`SWR_LIBC_0038`).
```

```{ver} Test of sysroot IANA tzcode and tzdata in QEMU and CTest
:id: VER_LIBC_0039
:status: active
:tags: integration
:verifies: SWR_LIBC_0039

The QEMU test harness starts `tztest` (`tests/tztest/test_tz.c`). This test runs
`/usr/bin/zdump` against pre-populated `/usr/share/zoneinfo` zones, runs
`/usr/sbin/zic` on upstream `tzdata` `etcetera` and `australasia`, and captures
`/usr/bin/tzselect` output. The `tests/test_runner.py --arch arm64` harness
starts the same test on QEMU `-M raspi4b`. CTest `libc.tzcode`
(`tests/boot/test_tzcode.py`) does a check of dynamic `libc.so` linkage, the ELF
machine, sysroot `TZif` files, and `boot.tar` entries for each architecture
({need}`SWR_LIBC_0039`).
```

```{ver} Ring 3 sysroot libarchive bsdtar verification
:id: VER_LIBC_0040
:status: active
:tags: integration
:verifies: SWR_LIBC_0040

The QEMU test harness starts `tartest` (`tests/tartest/test_tar.c`). This test
creates a `.tar` and a `.tar.gz` with `/usr/bin/tar`. It checks the `ustar` and
gzip magic fields, lists members, extracts both archives, and compares member
bytes. It captures `/usr/bin/ldd /usr/bin/tar` output for `libc.so` and
`libz.so.1`. The `tests/test_runner.py --arch arm64` harness starts the same
test on QEMU `-M raspi4b`. CTest `libc.tar` (`tests/boot/test_tar.py`) does a
check of `PT_INTERP`, `DT_NEEDED`, and the ELF machine with `llvm-readelf` and
of the `boot.tar` entry for each architecture ({need}`SWR_LIBC_0040`).
```

```{ver} Test of the POSIX.1-2024 XCU cat utility in QEMU
:id: VER_LIBC_0041
:status: active
:tags: integration
:verifies: SWR_LIBC_0043

The QEMU test harness starts `utilstest` (`tests/utilstest/test_cat.c`). This
test does a check of `/bin/cat` `stdin`, `file` operands, and repeated `-`
operands. It covers the `-u` option with unbuffered FIFO writes, `--`, exit
statuses, and `stderr` diagnostics. It sets the `V1_chap08` environment
variables. It also does a check of the default `SIGINT` action and an inherited
`SIG_IGN` disposition ({need}`SWR_LIBC_0043`).
```

```{ver} Test of the POSIX.1-2024 XCU dot special built-in in QEMU
:id: VER_LIBC_0042
:status: active
:tags: integration
:verifies: SWR_LIBC_0044

The QEMU test harness starts `shtest` (`tests/shtest/test_dot.c`). This test
does a check of the `.` operand, `PATH` lookup, `stdin` passthrough, output
files, `stderr` diagnostics, and the `set -a` export environment. It covers
asynchronous `SIGINT` delivery with a trap action and the default disposition.
It checks the exit status of success, `return`, an empty file, extra operands, a
missing operand, and a missing file ({need}`SWR_LIBC_0044`).
```

```{ver} Test of the POSIX.1-2024 XCU colon special built-in in QEMU
:id: VER_LIBC_0043
:status: active
:tags: integration
:verifies: SWR_LIBC_0045

The QEMU test harness starts `shtest` (`tests/shtest/test_colon.c`). This test
does a check of the `:` status, argument expansion with assignment side effects,
silent output, and `stdin` passthrough. It covers the `set -e` continuation, the
`EXIT` trap interaction, and asynchronous `SIGINT` delivery under the default
disposition ({need}`SWR_LIBC_0045`).
```

```{ver} Test of the POSIX.1-2024 XCU alias regular built-in in QEMU
:id: VER_LIBC_0044
:status: active
:tags: integration
:verifies: SWR_LIBC_0046

The QEMU test harness starts `shtest` (`tests/shtest/test_alias.c`). This test
does a check of the definition, redefinition, listing, and name operands, and of
the `--` end-of-options argument. It covers alias substitution in one command
list and in subshells, quoted names, and the reinput output quoting. It covers
the `V1_chap08` environment variables, `stdin` passthrough, and `stderr`
diagnostics. It checks the exit statuses and the default asynchronous signal
disposition ({need}`SWR_LIBC_0046`).
```

```{ver} Test of the POSIX.1-2024 XCU basename utility in QEMU
:id: VER_LIBC_0045
:status: active
:tags: integration
:verifies: SWR_LIBC_0047

The QEMU test harness starts `utilstest` (`tests/utilstest/test_basename.c`).
This test does a check of the `string` and `suffix` operands, trailing and
slash-only pathnames, the null string, and `--`. It covers the unused `stdin`,
the `V1_chap08` environment variables, `NLSPATH` message catalogs with `%N` and
`%L`, byte-transparent output, exit statuses, and asynchronous signal defaults
({need}`SWR_LIBC_0047`).
```

```{ver} Test of the POSIX.1-2024 XCU dirname utility in QEMU
:id: VER_LIBC_0046
:status: active
:tags: integration
:verifies: SWR_LIBC_0048

The QEMU test harness starts `utilstest` (`tests/utilstest/test_dirname.c`).
This test does a check of the `string` operand, trailing and slash-only
pathnames, the null string, and `--`. It covers the unused `stdin`, the
`V1_chap08` environment variables, `NLSPATH` message catalogs with `%N` and
`%L`, byte-transparent output, exit statuses, and asynchronous signal defaults
({need}`SWR_LIBC_0048`).
```

```{ver} Test of the POSIX.1-2024 XCU cmp utility in QEMU
:id: VER_LIBC_0047
:status: active
:tags: integration
:verifies: SWR_LIBC_0049

The QEMU test harness starts `utilstest` (`tests/utilstest/test_cmp.c`). This
test does a check of the `-l` and `-s` options, the `-` stdin operands, `--`,
and operand errors. It covers the difference formats, the `EOF` diagnostic, and
byte-transparent `V1_chap08` output. It also covers `NLSPATH` message catalogs
with `%N` and `%L`, the closed-stdout write error, exit statuses, and
asynchronous signal defaults ({need}`SWR_LIBC_0049`).
```

```{ver} Test of the POSIX.1-2024 XCU cksum utility in QEMU
:id: VER_LIBC_0048
:status: active
:tags: integration
:verifies: SWR_LIBC_0050

The QEMU test harness starts `utilstest` (`tests/utilstest/test_cksum.c`). This
test does a check of the CRC-32 golden vectors, file operands, the `stdin` and
`-` operands, `--`, and operand errors. It covers binary and multi-buffer
inputs, the `V1_chap08` environment variables, byte-transparent output, the
closed-stdout write error, exit statuses, and asynchronous signal defaults
({need}`SWR_LIBC_0050`).
```

```{ver} Test of the POSIX.1-2024 XCU comm utility in QEMU
:id: VER_LIBC_0049
:status: active
:tags: integration
:verifies: SWR_LIBC_0051

The QEMU test harness starts `utilstest` (`tests/utilstest/test_comm.c`). This
test does a check of the column formats, the `-1`, `-2`, and `-3` options, the
`stdin` and `-` operands, `--`, and operand errors. It covers duplicate and
empty lines, the `V1_chap08` environment variables, byte-transparent output, the
closed-stdout write error, exit statuses, and asynchronous signal defaults
({need}`SWR_LIBC_0051`).
```

```{ver} Test of the POSIX.1-2024 XCU cut utility in QEMU
:id: VER_LIBC_0050
:status: active
:tags: integration
:verifies: SWR_LIBC_0052

The QEMU test harness starts `utilstest` (`tests/utilstest/test_cut.c`). This
test does a check of the `-b`, `-c`, and `-f` range selections. It covers the
`-d`, `-s`, and `-n` options, the `stdin` and `-` operands, `--`, and option
errors. It also covers the `V1_chap08` environment variables, byte-transparent
output, the closed-stdout write error, exit statuses, and asynchronous signal
defaults ({need}`SWR_LIBC_0052`).
```

```{ver} Test of the POSIX.1-2024 XCU env utility in QEMU
:id: VER_LIBC_0051
:status: active
:tags: integration
:verifies: SWR_LIBC_0053

The QEMU test harness starts `utilstest` (`tests/utilstest/test_env.c`). This
test does a check of the `-i` option, the `name=value` operands, utility
invocation with arguments, and exit status passthrough. It covers the `PATH`
operand search, `--` and `-`, and the 126 and 127 exec failures. It also covers
the `V1_chap08` environment variables, byte-transparent output, the
closed-stdout write error, and asynchronous signal defaults
({need}`SWR_LIBC_0053`).
```

```{ver} Test of the POSIX.1-2024 XCU expand utility in QEMU
:id: VER_LIBC_0052
:status: active
:tags: integration
:verifies: SWR_LIBC_0054

The QEMU test harness starts `utilstest` (`tests/utilstest/test_expand.c`). This
test does a check of the default 8-column and custom tab stops. It covers the
`-t` uniform width and stop list, the `stdin` and `-` operands, `--`, and option
and tablist errors. It also covers the `V1_chap08` environment variables, the
closed-stdout write error, exit statuses, and asynchronous signal defaults
({need}`SWR_LIBC_0054`).
```

```{ver} Test of the POSIX.1-2024 XCU false utility in QEMU
:id: VER_LIBC_0053
:status: active
:tags: integration
:verifies: SWR_LIBC_0055

The QEMU test harness starts `utilstest` (`tests/utilstest/test_false.c`). This
test does a check of the bare synopsis, ignored operands, and the always-present
exit status 1 with no output. It also covers the `V1_chap08` environment
variables, unread `stdin` data, the empty output file, closed `stdin` and
`stdout`, and asynchronous signal defaults ({need}`SWR_LIBC_0055`).
```

```{ver} Test of the POSIX.1-2024 XCU head utility in QEMU
:id: VER_LIBC_0054
:status: active
:tags: integration
:verifies: SWR_LIBC_0056

The QEMU test harness starts `utilstest` (`tests/utilstest/test_head.c`). This
test does a check of the default 10-line count and the `-n` and `-c` counts. It
covers the multiple-file headers, the `stdin` and `-` operands, `--`, and option
and count errors. It also covers the `V1_chap08` environment variables, the
closed-stdout write error, exit statuses, and asynchronous signal defaults
({need}`SWR_LIBC_0056`).
```

```{ver} Test of the POSIX.1-2024 XCU paste utility in QEMU
:id: VER_LIBC_0055
:status: active
:tags: integration
:verifies: SWR_LIBC_0057

The QEMU test harness starts `utilstest` (`tests/utilstest/test_paste.c`). This
test does a check of the default parallel merge, the `-d` list, and the `-s`
serial mode. It covers escape sequences, UTF-8 delimiters, circular `stdin`
reads, `--`, and empty files. It also covers option, operand, input, and
`stdout` errors. It also covers the `V1_chap08` environment variables, the
closed-stdout write error, and asynchronous signal defaults
({need}`SWR_LIBC_0057`).
```

```{ver} Test of the POSIX.1-2024 XCU tee utility in QEMU
:id: VER_LIBC_0056
:status: active
:tags: integration
:verifies: SWR_LIBC_0058

The QEMU test harness starts `utilstest` (`tests/utilstest/test_tee.c`). This
test does a check of the zero-operand copy and the output file copies. It covers
13 simultaneous files, `-a` append, default truncate, and binary transparency.
It also covers empty input, `--`, and the literal `-` operand. It also covers
partial-failure continuation and both SIGINT behaviors.

The test also covers option, `stdin`, and `stdout` errors. It also covers the
`V1_chap08` environment variables and inherited signal dispositions
({need}`SWR_LIBC_0058`).
```

```{ver} Test of the POSIX.1-2024 XCU uniq utility in QEMU
:id: VER_LIBC_0057
:status: active
:tags: integration
:verifies: SWR_LIBC_0059

The QEMU test harness starts `utilstest` (`tests/utilstest/test_uniq.c`). This
test does a check of the default deduplication, `-c` counts, `-d` repeated
lines, `-u` single lines, and the combined filter modes. It covers `-f fields`
with leading blanks and over-ranges, `-s char` with `-f` combinations, and UTF-8
multibyte character skipping. It also covers `stdin`, the `-` operand, `--`, the
`output_file` operand, and option, file, and closed-stdout errors.

The test also covers the `V1_chap08` environment variables and inherited signal
dispositions ({need}`SWR_LIBC_0059`).
```

```{ver} Test of the POSIX.1-2024 XCU unexpand utility in QEMU
:id: VER_LIBC_0058
:status: active
:tags: integration
:verifies: SWR_LIBC_0060

The QEMU test harness starts `utilstest` (`tests/utilstest/test_unexpand.c`).
This test does a check of the default leading-only 8-column conversion and the
`-a` all-blanks conversion. It covers the `-t` uniform width, comma and
multi-blank stop lists, and the `-t` implies `-a` behavior. It also covers the
single-space rule, tabs preserved past the last stop, backspace column
decrement, and UTF-8 column alignment.

The test also covers `stdin`, the `-` operand, `--`, multiple files, option,
tablist, file, directory, and closed-stdout errors. It also covers the
`V1_chap08` environment variables and inherited signal dispositions
({need}`SWR_LIBC_0060`).
```

```{ver} Test of the POSIX.1-2024 XCU wc utility in QEMU
:id: VER_LIBC_0059
:status: active
:tags: integration
:verifies: SWR_LIBC_0061

The QEMU test harness starts `utilstest` (`tests/utilstest/test_wc.c`). This
test does a check of the default three-count report and the single-count `-l`,
`-w`, `-c`, and `-m` reports with combined options. It covers the empty file,
the missing final newline, all white space types, and embedded NUL bytes in
binary input. It also covers UTF-8 character and byte counts. One check sends a
multibyte sequence across a `fread()` chunk boundary.

The test also covers `stdin`, the `-` operand, `--`, the `total` row, unknown
option, `-c` with `-m`, missing file, directory operand, and closed-stdout
errors. It also covers the `V1_chap08` environment variables and inherited
signal dispositions ({need}`SWR_LIBC_0061`).
```

```{ver} Test of the POSIX.1-2024 XCU split utility in QEMU
:id: VER_LIBC_0060
:status: active
:tags: integration
:verifies: SWR_LIBC_0062

The QEMU test harness starts `utilstest` (`tests/utilstest/test_split.c`). This
test does a check of the default 1000-line split and the `-l` line split with a
trailing partial line. It covers the `-b` byte split with exact sizes, the `k`
multiplier, and embedded NUL bytes. It also covers the `-a` suffix widths and
suffix exhaustion with status `1`.

The test also covers empty input, `stdin`, the `-` operand, `--`, custom
prefixes, option, operand, missing file, directory, and write errors. It also
covers the `V1_chap08` environment variables and inherited signal dispositions
({need}`SWR_LIBC_0062`).
```

```{ver} Test of the POSIX.1-2024 XCU tail utility in QEMU
:id: VER_LIBC_0061
:status: active
:tags: integration
:verifies: SWR_LIBC_0063

The QEMU test harness starts `utilstest` (`tests/utilstest/test_tail.c`). This
test does a check of the default 10-line output, the `-n` line counts, and the
`-c` byte counts. It covers the `+N`, `N`, and `-N` count forms with zero
counts, overflow rejection, embedded NUL bytes, and final partial lines.

The test also covers `stdin`, the `-` operand, `--`, count override order,
option, operand, missing file, directory, and closed-stdout errors. It also
covers `-f` follow mode on a regular file and a named FIFO, `-f` on a pipe
`stdin`, and `SIGTERM` and `SIGINT` termination. It also covers the `V1_chap08`
environment variables ({need}`SWR_LIBC_0063`).
```

```{ver} Test of the POSIX.1-2024 XCU tr utility in QEMU
:id: VER_LIBC_0062
:status: active
:tags: integration
:verifies: SWR_LIBC_0064

The QEMU test harness starts `utilstest` (`tests/utilstest/test_tr.c`). This
test does a check of the four synopses with basic translation, backslash
escapes, character classes, equivalence classes, and the repeat notations of
`string2`.

The test also covers the `-d`, `-s`, and `-ds` modes and the `-c` and `-C`
complements with embedded NUL bytes.

It also covers option, operand, set, repeat, and closed `stdout` errors,
`SIGTERM` and `SIGINT` termination, and the `V1_chap08` environment variables
({need}`SWR_LIBC_0064`).
```

```{ver} Test of the POSIX.1-2024 XCU uname utility in QEMU
:id: VER_LIBC_0063
:status: active
:tags: integration
:verifies: SWR_LIBC_0065

The QEMU test harness starts `utilstest` (`tests/utilstest/test_uname.c`). This
test does a check of the default form, the `-a` form, and the single `-s`, `-n`,
`-r`, `-v`, and `-m` options. Every assertion compares against the live `struct
utsname` fields.

The test also covers grouped, repeated, and reordered options with the fixed
print order. It also covers the `--` end-of-options form and the option,
operand, and closed `stdout` error paths.

It also covers the `V1_chap08` environment variables and the default
asynchronous signal behavior ({need}`SWR_LIBC_0065`).
```

```{ver} Test of the POSIX.1-2024 XCU sleep utility in QEMU
:id: VER_LIBC_0064
:status: active
:tags: integration
:verifies: SWR_LIBC_0066

The QEMU test harness starts `utilstest` (`tests/utilstest/test_sleep.c`). This
test does a check of the synopsis, the immediate `sleep 0` forms, and the
measured `sleep 1` runs with empty `stdout` and `stderr`.

The test also covers the `--` end-of-options form, the option, operand, and
invalid `time` error paths, and the `V1_chap08` environment variables.

It also covers the early `SIGALRM` termination with status `0`, the retained
`SIG_IGN` disposition, and the default asynchronous `SIGINT` and `SIGTERM`
termination ({need}`SWR_LIBC_0066`).
```

```{ver} Test of the POSIX.1-2024 XCU tsort utility in QEMU
:id: VER_LIBC_0065
:status: active
:tags: integration
:verifies: SWR_LIBC_0067

The QEMU test harness starts `utilstest` (`tests/utilstest/test_tsort.c`). This
test does a check of the DAG ordering, self-pairs, duplicate edges, and the
empty and whitespace-only inputs.

The test also covers the `file` operand, the `stdin` default and `-` forms, and
the `--` end-of-options form with a leading-hyphen file name. It also covers the
odd token count and the cycle detection with a deterministic break.

It also covers the `-w` cycle-count exit status on a DAG, one cycle, and two
cycles. It also covers the cycle-count cap at `124`. It also checks that the
cycle diagnostic names the nodes inside the real cycle.

It also covers the option, operand, missing file, and directory operand error
paths. It also covers the `V1_chap08` environment variables, the closed `stdout`
error path, and the default asynchronous signal behavior
({need}`SWR_LIBC_0067`).
```

```{ver} Test of the POSIX.1-2024 XCU true utility in QEMU
:id: VER_LIBC_0066
:status: active
:tags: integration
:verifies: SWR_LIBC_0068

The QEMU test harness starts `utilstest` (`tests/utilstest/test_true.c`). This
test does a check of the bare synopsis, ignored operands, and the always-present
exit status 0 with no output. It also covers the `V1_chap08` environment
variables, unread `stdin` data, the empty output file, closed `stdin` and
`stdout`, and asynchronous signal defaults ({need}`SWR_LIBC_0068`).
```

```{ver} Test of the POSIX.1-2024 XCU tty utility in QEMU
:id: VER_LIBC_0067
:status: active
:tags: integration
:verifies: SWR_LIBC_0069

The QEMU test harness starts `utilstest` (`tests/utilstest/test_tty.c`). This
test does a check of a real PTY slave on `stdin` with the exact terminal
pathname, the `--` form, and the exit status 0. It also covers pipe and
`/dev/null` `stdin` with the `not a tty` message and status 1. It also covers
unread `stdin` data, the unknown option, operand, and `--` operand usage
diagnostics with status 2, and the closed `stdout` error path. It also covers
the `V1_chap08` environment variables and asynchronous signal defaults
({need}`SWR_LIBC_0069`).
```

```{ver} Test of the POSIX.1-2024 XCU readlink utility in QEMU
:id: VER_LIBC_0068
:status: active
:tags: integration
:verifies: SWR_LIBC_0070

The QEMU test harness starts `utilstest` (`tests/utilstest/test_readlink.c`).
This test does a check of absolute, relative, chained, and dangling symbolic
links with the exact raw target and the exit status 0. It also covers the `-n`
option with repeated forms, the `--` end-of-options form with a leading-hyphen
link name, and the usage diagnostics with status 1. It also covers the regular
file, directory, missing path, trailing slash, and closed `stdout` error paths.
It also covers the `V1_chap08` environment variables and asynchronous signal
defaults ({need}`SWR_LIBC_0070`).
```

```{ver} Test of the POSIX.1-2024 XCU realpath utility in QEMU
:id: VER_LIBC_0069
:status: active
:tags: integration
:verifies: SWR_LIBC_0071

The QEMU test harness starts `utilstest` (`tests/utilstest/test_realpath.c`).
This test does a check of existing files, directories, the root, dot paths, and
symlinks with the exact canonical path and the exit status 0. It also covers the
default `-E` expansion of a missing final component, dangling symlinks, and
ignored trailing slashes. It also covers the `-e` rejections, the
last-option-wins precedence, and the `--` end-of-options form. It also covers
the intermediate, non-directory parent, dangling expanded prefix, symlink loop,
empty operand, usage, and closed `stdout` error paths. It also covers the
`V1_chap08` environment variables and asynchronous signal defaults
({need}`SWR_LIBC_0071`).
```

```{ver} Test of the POSIX.1-2024 XCU rmdir utility in QEMU
:id: VER_LIBC_0070
:status: active
:tags: integration
:verifies: SWR_LIBC_0072

The QEMU test harness starts `utilstest` (`tests/utilstest/test_rmdir.c`). This
test does a check of single removal, left-to-right operand order, and the `-p`
parent walk with repeated and trailing slashes. It also covers the `--`
end-of-options form with a leading-hyphen operand name. It also covers the usage
diagnostics and the non-empty parent, regular file, missing path, and symlink
error paths with status 1. It also covers the `V1_chap08` environment variables
and asynchronous signal defaults ({need}`SWR_LIBC_0072`).
```

```{ver} Test of the POSIX.1-2024 XCU mkdir utility in QEMU
:id: VER_LIBC_0071
:status: active
:tags: integration
:verifies: SWR_LIBC_0073

The QEMU test harness starts `utilstest` (`tests/utilstest/test_mkdir.c`). This
test does a check of single and multiple creation, left-to-right operand order,
and default `umask` application. It also covers the `-m` octal and symbolic
modes, repeated `-m` last wins, and special permission bits. It also covers the
`-p` nested creation, repeated and trailing slashes, existing directory
ignoring, restrictive `umask` parent creation, and the `--` leading-hyphen
operand form. It also covers the usage, invalid mode, empty operand, existing
file, and missing parent error paths with status 1. It also covers the
`V1_chap08` environment variables and asynchronous signal defaults
({need}`SWR_LIBC_0073`).
```

```{ver} Test of the POSIX.1-2024 XCU mkfifo utility in QEMU
:id: VER_LIBC_0072
:status: active
:tags: integration
:verifies: SWR_LIBC_0074

The QEMU test harness starts `utilstest` (`tests/utilstest/test_mkfifo.c`). This
test does a check of single and multiple FIFO creation, a write and read
round-trip through a created FIFO, and default `umask` application. It also
covers the `-m` octal and symbolic modes relative to `a=rw`, repeated `-m` last
wins, and exact modes without `umask` stripping. It also covers the `--`
end-of-options form with a leading-hyphen operand name. It also covers the
usage, invalid mode, existing file, and missing parent error paths with exit
status `1`. It also covers the `V1_chap08` environment variables and
asynchronous signal defaults ({need}`SWR_LIBC_0074`).
```

```{ver} Test of the POSIX.1-2024 XCU pathchk utility in QEMU
:id: VER_LIBC_0073
:status: active
:tags: integration
:verifies: SWR_LIBC_0075

The QEMU test harness starts `utilstest` (`tests/utilstest/test_pathchk.c`).
This test does a check of valid default-mode pathnames, the non-directory
component error, the unsearchable directory error, and the length limit errors.
It also covers the `-p` portable character set and limit boundaries. It also
covers the `-P` empty pathname and leading-hyphen checks, the combined `-pP` and
`-Pp` options, and the `--` end-of-options form. It also covers the multiple
operand processing, the unknown option, and the missing operand error paths with
exit status `1`. It also covers the `V1_chap08` environment variables and
asynchronous signal defaults ({need}`SWR_LIBC_0075`).
```

```{ver} Test of the POSIX.1-2024 XCU logname utility in QEMU
:id: VER_LIBC_0074
:status: active
:tags: integration
:verifies: SWR_LIBC_0076

The QEMU test harness starts `utilstest` (`tests/utilstest/test_logname.c`).
This test does a check of the default output, the `--` form, and the exact
output line from `getlogin()`. It also covers the ignored `LOGNAME` variable and
the unknown option, trailing operand, and operand after `--` error paths with
status 1. It also covers the closed `stdout` diagnostic, the unread `stdin`
pipe, the `V1_chap08` environment variables, and asynchronous signal defaults
({need}`SWR_LIBC_0076`).
```

```{ver} Test of the POSIX.1-2024 fsync interface and ext2 flush in QEMU
:id: VER_LIBC_0075
:status: active
:tags: integration
:verifies: SWR_LIBC_0077

The QEMU test harness starts `ext2test` (`tests/ext2test/test_ext2.c`). This
test checks `EBADF` for negative and closed descriptors. It also checks `EINVAL`
for pipe, FIFO, socket, terminal, and `/dev/null` descriptors.

It covers `fsync` success on `tmpfs` and `bootfs` files without advancing the
`/dev/blk` flush counter. It also covers an atomic save on ext2 (`write`,
`fchmod` to `0640`, `fsync`, `rename`, and directory `fsync`). It checks both
the `vfsserv` `VFS_OP_STATS` counter and the `blkdrv` `BLK_OP_FLUSH` counter
after an ext2 `fsync`.

The `aiotest` covers `aio_fsync(O_SYNC)` and `aio_fsync(O_DSYNC)`, FIFO
submission ordering, `EBADF` on read-only and invalid descriptors, and
asynchronous `EINVAL` for pipes. The `utilstest` covers `sysconf(_SC_FSYNC)`
equal to the `_POSIX_FSYNC` header macro.

The `ipc.vfs_persist` CTest (`tests/boot/test_ext2_persist.py`) reboots QEMU on
the same disk image. It verifies the fsync-flushed marker bytes and `0640`
permissions with zero data loss on both architectures ({need}`SWR_LIBC_0077`).
```

```{ver} Test of the POSIX.1-2024 wcwidth and wcswidth interfaces in QEMU
:id: VER_LIBC_0076
:status: active
:tags: integration
:verifies: SWR_LIBC_0078

The QEMU test harness starts `libctest` (`tests/libctest/test_libc_issue8.c`).
This test checks `wcwidth` and `wcswidth` in the `C` locale, `C.UTF-8`,
case-insensitive UTF-8 locale names with `@modifier`, and both directions of
per-thread `uselocale`. It checks `L'\0'`, ASCII printable codes, control and C1
codes, surrogates, noncharacters, line and paragraph separators, and
out-of-range codes. It checks combining marks, format characters, Hangul Jamo
Extended-B, soft hyphen, and prepended marks. It also checks box drawing,
Braille, PUA, emoji, and East Asian wide glyphs through the CJK Extension
planes.

The test covers `wcswidth` for box drawing, CJK, and mixed strings. It covers
`n` equal to `0` (including `NULL`), `NULL` with non-zero `n`, empty strings,
and an explicit `L'\0'` stop. It also covers `n` truncation before wide and
control characters, plus embedded control and surrogate rejection.

The test checks that neither function changes a non-zero `errno` sentinel and
that width classes agree with `iswprint`, `iswcntrl`, and `iswspace`. Gate 1
(`tests/posix/test_headers.py`) checks `_XOPEN_SOURCE=800` visibility and strict
`_POSIX_C_SOURCE=202405L` namespace hygiene ({need}`SWR_LIBC_0078`).
```

```{ver} End-to-end verification of microkernel-dev Debian SDK packages
:id: VER_LIBC_0077
:status: active
:tags: integration
:verifies: SWR_LIBC_0079

CTest `sdk.deb_build` (`tests/sdk/test_deb_sdk.py`) runs `cpack -G DEB` on both
`x86-64` and `arm64` and verifies `microkernel-dev-<arch>_<ver>_all.deb` and
`microkernel-ports-dev-<arch>_<ver>_all.deb`. It checks Debian control metadata,
zero Clang header leakage, zero port leakage in the core package, and manual
installation under `/usr/share/doc/`. It also checks minor, major, and raw
symbolic link chains across `libc`, `libz`, `libcrypto`, and `libssl`. It
extracts the packages outside the repository and compiles static Ring 3 servers,
dynamic executables, versioned shared libraries, and `zlib`/OpenSSL programs. It
runs both CMake (`MicrokernelToolchain.cmake`) and `microkernel-<arch>-cc` and
checks ELF machine, `PT_INTERP`, `DT_NEEDED`, `DT_SONAME`, and `W^X` segments
({need}`SWR_LIBC_0079`).
```
