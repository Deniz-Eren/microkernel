# System and Software Requirements — LIBC

The `LIBC` domain includes the freestanding Ring 3 C17 runtime, public headers,
syscall wrappers, and POSIX.1-2024 Issue 8 Base rules.

```{sys} Give a freestanding C17 library for POSIX.1-2024
:id: SYS_LIBC_0001
:status: active

The system must give a freestanding Ring 3 C17 library and public header set.
These interfaces must operate for user executables and obey POSIX.1-2024 Issue 8
Base rules.
```

```{swr} Give freestanding crt0, C helpers, and syscall wrappers
:id: SWR_LIBC_0001
:status: active
:derives: SYS_LIBC_0001

The C library must give `crt0`, the signal trampoline, console output, string
and heap helpers, and syscall wrappers. All C library code must compile with
`-ffreestanding -Wall -Wextra -Werror` ({need}`SYS_LIBC_0001`).
```

```{swr} Keep Issue 8 headers isolated with clean namespaces
:id: SWR_LIBC_0002
:status: active
:posix: XBD/unistd.h (BASE), XBD/13-14, XSH/2.2
:derives: SYS_LIBC_0001
:traces: BDR_0003, ADR_0003

Each POSIX.1-2024 header must compile alone with `-std=c17 -Wall -Wextra -Werror
-pedantic`, `-D_POSIX_C_SOURCE=202405L`, and `-D_XOPEN_SOURCE=800` ([XBD
13][xbd-13], [XBD 14][xbd-14], [XSH 2.2][xsh-02]). `<unistd.h>`
([unistd.h][hdr-unistd]) must set `_POSIX_VERSION` and `_POSIX2_VERSION` to
`202405L` and must not include `<sys/microkernel.h>`. It must keep internal
names in `__` or `_[A-Z]` and put option groups behind `_POSIX_*` macros
({need}`SYS_LIBC_0001`).
```

```{swr} Give thread-local errno isolated from raw syscalls
:id: SWR_LIBC_0003
:status: active
:posix: XBD/errno.h (CX), XSH/2.3
:derives: SYS_LIBC_0001
:traces: BDR_0003, ADR_0003

`<errno.h>` ([errno.h][hdr-errno]) must give thread-local `errno` to obey [XSH
2.3][xsh-02]. Libc wrappers must isolate raw syscall error codes from `errno`
and set `errno` only on an error. Wrappers must not set `errno` to 0 on success
and must obey the mandatory error sequence ({need}`SYS_LIBC_0001`).
```

```{swr} Give mandatory POSIX.1-2024 thread cancellation points
:id: SWR_LIBC_0004
:status: active
:posix: XSH/2.9.5 (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003, ADR_0003, ADR_0013

Libc wrappers for mandatory cancellation points (`read`, `write`, `open`,
`close`, `nanosleep`, `clock_nanosleep`, `ppoll`, `pthread_cond_wait`,
`pthread_cond_clockwait`, `sem_wait`, `waitpid`, and the full [XSH 2.9][xsh-02]
set) must examine deferred cancellation at safe points when the thread does not
lock a mutex ({need}`SYS_LIBC_0001`).
```

```{swr} Give new POSIX.1-2024 Base functions and C17/C11 headers
:id: SWR_LIBC_0005
:status: active
:posix: XSH/getentropy (BASE), XSH/strlcpy (CX), XBD/stdatomic.h (CX)
:derives: SYS_LIBC_0001
:traces: BDR_0003, ADR_0003, ADR_0014

With `-D_POSIX_C_SOURCE=202405L`, `libc` must give new Issue 8 Base functions
`strlcpy`, `strlcat`, `reallocarray`, `getentropy` ([getentropy][fn-getent]),
and `secure_getenv`. It must also give `<stdatomic.h>`, `<stdalign.h>`, and
`<uchar.h>` ({need}`SYS_LIBC_0001`).
```

```{swr} Give Ring 3 POSIX.1-2024 XCU shell utility
:id: SWR_LIBC_0006
:status: active
:posix: XCU/2 (BASE), XCU/read (BASE), XCU/set (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003, ADR_0003, ADR_0021

A Ring 3 command shell (`sh`) and primary utilities must do pipelines and
redirections with `fork`, `execvp`, `pipe2`, and `dup2`. The shell must include
Issue 8 `$'...'` syntax, `set -o pipefail`, and `read -d`
({need}`SYS_LIBC_0001`).
```

```{swr} Give POSIX.1-2024 buffered stdio, env, execvp, and primary headers
:id: SWR_LIBC_0007
:status: active
:posix: XBD/ctype.h (CX), XSH/fopen (CX), XSH/setenv (BASE), XSH/exec (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003, ADR_0003, ADR_0019

`libc` must give `<ctype.h>`, `<assert.h>`, `<inttypes.h>`, `<strings.h>`, and
`<limits.h>` with POSIX limits. It must also give buffered `<stdio.h>` (`fopen`,
`fdopen`, `fclose`, `fread`, `fwrite`, `fgets`, `fseek`, `fileno`), `setenv`,
`unsetenv`, `execv`, `execvp`, `strdup`, `strstr`, and `strerror`
({need}`SYS_LIBC_0001`).
```

```{swr} Give more POSIX.1-2024 Base headers and standard C utilities
:id: SWR_LIBC_0008
:status: active
:posix: XBD/sys/utsname.h (BASE), XBD/endian.h (BASE), XBD/sched.h (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003, ADR_0003

`libc` must record compiler freestanding headers in Gate 2 and give
`<sys/utsname.h>`, `<endian.h>`, `<sched.h>`, `<setjmp.h>`, `<sys/times.h>`, and
`<fnmatch.h>`. It must also give `atexit`, `qsort`, `bsearch`, `strtol`,
`strtoul`, `getopt`, `alarm`, `rename`, and `realpath` ({need}`SYS_LIBC_0001`).
```

```{swr} Give POSIX.1-2024 <math.h> and <fenv.h> with x86-64-v3 FMA
:id: SWR_LIBC_0009
:status: active
:posix: XBD/math.h (CX), XBD/fenv.h (CX)
:derives: SYS_LIBC_0001
:traces: BDR_0003, ADR_0003, ADR_0026

`libc` must give `<fenv.h>` (`FE_*` modes and IEEE-754 error flags through
`MXCSR`) and `<math.h>` (IEEE-754 class, `round`, `sqrt`, `fma`, exponential,
logarithmic, `pow`, and trigonometric functions) compiled for `x86-64-v3` with
hardware `FMA` ({need}`SYS_LIBC_0001`).
```

```{swr} Give full Base <stdio.h>, <stdlib.h>, <string.h>, and <time.h>
:id: SWR_LIBC_0010
:status: active
:posix: XBD/stdio.h (CX), XBD/stdlib.h (CX), XBD/string.h (CX), XBD/time.h (CX)
:derives: SYS_LIBC_0001
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0032

`libc` must give Base `<stdio.h>` input scan, line input, descriptor and string
format helpers, memory streams, `freopen`, and `fgetpos`/`fsetpos` in Ring 3. It
must give `<stdlib.h>` `strtod`/`strtof`/`strtold`/`atof`, `aligned_alloc`,
`quick_exit`/`at_quick_exit`, `div`/`ldiv`/`lldiv`, `rand`/`srand`, `qsort_r`,
and `getsubopt`. It must give `stpcpy`, `stpncpy`, `memmem`, `strerror_r`, and
Base `<time.h>` calendar, `strftime`, `clock`, and `timespec_get` interfaces
({need}`SYS_LIBC_0001`).
```

```{swr} Give ISO C17 and POSIX.1-2024 <complex.h> and <tgmath.h>
:id: SWR_LIBC_0011
:status: active
:posix: XBD/complex.h (CX), XBD/tgmath.h (CX)
:derives: SYS_LIBC_0001
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0033

`libc` must give `<complex.h>` (`CMPLX*`, `cabs*`, `carg*`, `cimag*`, `creal*`,
`conj*`, `cproj*`, `csqrt*`, `cexp*`, `clog*`, `cpow*`, and complex
trigonometric and hyperbolic functions). It must also give `<tgmath.h>`
type-generic macros for `<math.h>` and `<complex.h>` in Ring 3
({need}`SYS_LIBC_0001`).
```

```{swr} Give Base futimens, utimensat, lgamma*, tzset, and tzname
:id: SWR_LIBC_0012
:status: active
:posix: XBD/sys_stat.h (CX), XBD/math.h (CX), XBD/time.h (CX)
:derives: SYS_LIBC_0001, SYS_IPC_0001
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0034

`libc` and `vfsserv` must give async-signal-safe `futimens` and `utimensat` with
`UTIME_NOW` and `UTIME_OMIT` in Ring 3. `libc` must give `lgamma`, `lgammaf`,
and `lgammal` in `<math.h>` and `<tgmath.h>`, and `tzset` and `tzname` in
`<time.h>`. It must not show XSI symbols with `_POSIX_C_SOURCE=202405L`
({need}`SYS_LIBC_0001`, {need}`SYS_IPC_0001`).
```

```{swr} Give <locale.h>, *_l helpers, multibyte, and primary wchar/wctype
:id: SWR_LIBC_0013
:status: active
:posix: XBD/locale.h (CX), XBD/wchar.h (CX), XBD/wctype.h (CX)
:derives: SYS_LIBC_0001
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0035

`libc` must give `<locale.h>` (`C` and `C.UTF-8` locales, `setlocale`,
`localeconv`, `newlocale`, `duplocale`, `freelocale`, `uselocale`, and
`getlocalename_l`) and `*_l` helpers in `<ctype.h>`, `<strings.h>`,
`<string.h>`, and `<time.h>`. It must give `<stdlib.h>` multibyte conversions,
`<wctype.h>`, primary `<wchar.h>` (`btowc`, `wctob`, `mbr*`, `mbs*`, `wcrtomb`,
`wmem*`, `wcs*`, `wcsto*`, `wcsftime`), and `<inttypes.h>`
`wcstoimax`/`wcstoumax` in Ring 3 ({need}`SYS_LIBC_0001`).
```

```{swr} Give wide-oriented FILE I/O, *wprintf, *wscanf, and open_wmemstream
:id: SWR_LIBC_0014
:status: active
:posix: XBD/wchar.h (CX), XBD/stdio.h (CX)
:derives: SYS_LIBC_0001
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0036

`libc` must extend Ring 3 `FILE` streams with wide orientation (`fwide`), wide
character I/O (`fgetwc`, `fgetws`, `fputwc`, `fputws`, `getwc`, `getwchar`,
`putwc`, `putwchar`, `ungetwc`), wide formatted I/O (`fwprintf`, `wprintf`,
`swprintf`, `vfwprintf`, `vwprintf`, `vswprintf`, `fwscanf`, `wscanf`,
`swscanf`, `vfwscanf`, `vwscanf`, `vswscanf`), and `open_wmemstream`
({need}`SYS_LIBC_0001`).
```

```{swr} Give <regex.h>, <glob.h>, <wordexp.h>, <tar.h>, and <cpio.h>
:id: SWR_LIBC_0015
:status: active
:posix: XBD/regex.h, XBD/glob.h, XBD/wordexp.h, XBD/tar.h, XBD/cpio.h (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0037

`libc` must give POSIX.1-2024 BRE and ERE pattern lookup (`regcomp`, `regexec`,
`regerror`, `regfree`), path lookup (`glob`, `globfree`), and shell word
expansion (`wordexp`, `wordfree`) in Ring 3. It must also give `<tar.h>` and
`<cpio.h>` archive format headers ({need}`SYS_LIBC_0001`).
```

```{swr} Give i18n headers, message catalogs, and i18n CLI utilities
:id: SWR_LIBC_0016
:status: active
:posix: XBD/langinfo.h, monetary.h, nl_types.h, iconv.h, libintl.h (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0038

`libc` must give `<langinfo.h>`, `<monetary.h>`, `<nl_types.h>`, `<iconv.h>`,
and `<libintl.h>` in Ring 3. User space must give `locale`, `localedef`,
`iconv`, `gencat`, `msgfmt`, `gettext`, and `ngettext` ({need}`SYS_LIBC_0001`).
```

```{swr} Give Ring 3 ELF64 ET_DYN dynamic load and <dlfcn.h>
:id: SWR_LIBC_0017
:status: active
:posix: XBD/dlfcn.h (BASE)
:derives: SYS_LIBC_0001, SYS_PROC_0001
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0039

`libc` must give `<dlfcn.h>` (`dlopen`, `dlsym`, `dlclose`, `dlerror`, `dladdr`)
in Ring 3. The loader must map `ET_DYN` objects with W^X `mmap` and `mprotect`,
do `x86-64` relocations, and do constructors and destructors
({need}`SYS_LIBC_0001`, {need}`SYS_PROC_0001`).
```

```{swr} Give POSIX.1-2024 XCU shell compound grammar and built-ins
:id: SWR_LIBC_0018
:status: active
:posix: XCU/2 (BASE), XCU/dot, XCU/colon, XCU/alias, XCU/command, XCU/getopts
:derives: SYS_LIBC_0001
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0040

`/boot/sh` must give `if`, `for`, `while`, `until`, `case`, subshells, `{ ... }`
groups, functions, `$(...)`, `$((...))`, parameter expansions, here-documents,
`<glob.h>` path expansion, and `trap`. It must also give `.`, `:`, `alias`,
`unalias`, `command`, `eval`, `exec`, `getopts`, `hash`, `return`, `shift`, and
`times` ({need}`SYS_LIBC_0001`).
```

```{swr} Give POSIX.1-2024 XCU grep, sed, find, xargs, expr, and printf
:id: SWR_LIBC_0019
:status: active
:posix: XCU/grep, XCU/sed, XCU/find, XCU/xargs, XCU/expr, XCU/printf (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0041

User space must give isolated Ring 3 utilities `grep`, `sed`, `find`, `xargs`,
`expr`, and `printf` with `<regex.h>` and `<fnmatch.h>` ({need}`SYS_LIBC_0001`).
```

```{swr} Give POSIX.1-2024 network Base headers, AF_INET/6 sockets, and netdb
:id: SWR_LIBC_0020
:status: active
:posix: XBD/netinet/in.h, netinet/tcp.h, arpa/inet.h, net/if.h, netdb.h (BASE)
:derives: SYS_LIBC_0001, SYS_IPC_0001
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0043

`libc` must connect `AF_INET` and `AF_INET6` sockets through `/dev/net` and give
`sendmsg`, `recvmsg`, and `sockatmark`. It must also give `<netinet/in.h>`,
`<netinet/tcp.h>`, `<arpa/inet.h>`, `<net/if.h>`, and `<netdb.h>`
(`hton*`/`ntoh*`, `inet_*`, `if_*`, `getaddrinfo`, `getnameinfo`,
`gai_strerror`, `get*ent`) ({need}`SYS_LIBC_0001`, {need}`SYS_IPC_0001`).
```

```{swr} Give POSIX.1-2024 XCU sort, field, and checksum text utilities
:id: SWR_LIBC_0021
:status: active
:posix: XCU/sort, XCU/uniq, XCU/cut, XCU/tr, XCU/tail, XCU/tee, XCU/paste
:derives: SYS_LIBC_0001
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0044

User space must give isolated Ring 3 utilities `sort`, `uniq`, `cut`, `tr`,
`tail`, `tee`, `paste`, `join`, and `cksum` with `libc`, `vfsserv`, and
`pipeserv` ({need}`SYS_LIBC_0001`).
```

```{swr} Give POSIX.1-2024 XCU diff, cmp, comm, and patch utilities
:id: SWR_LIBC_0022
:status: active
:posix: XCU/diff, XCU/cmp, XCU/comm, XCU/patch (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0045

User space must give isolated Ring 3 utilities `diff`, `cmp`, `comm`, and
`patch` with `libc` and `vfsserv` ({need}`SYS_LIBC_0001`).
```

```{swr} Give POSIX.1-2024 XCU pax archive utility
:id: SWR_LIBC_0023
:status: active
:posix: XCU/pax (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0046

User space must give the Ring 3 `pax` archive utility with `list`, `read`,
`write`, and `copy-pass` modes for `<tar.h>` `ustar` and `<cpio.h>` formats
({need}`SYS_LIBC_0001`).
```

```{swr} Give POSIX.1-2024 XCU split, format, and check utilities
:id: SWR_LIBC_0024
:status: active
:posix: XCU/split, XCU/csplit, XCU/fold, XCU/expand, XCU/unexpand, XCU/strings
:derives: SYS_LIBC_0001
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0047

User space must give isolated Ring 3 utilities `split`, `csplit`, `fold`,
`expand`, `unexpand`, `strings`, `tsort`, `file`, and `pr` with `libc`,
`vfsserv`, and `pipeserv` ({need}`SYS_LIBC_0001`).
```

```{swr} Give POSIX.1-2024 XCU awk and ed utilities
:id: SWR_LIBC_0025
:status: active
:posix: XCU/awk, XCU/ed (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0048

User space must give the Ring 3 `awk` pattern language and `ed` line editor with
`<regex.h>`, `<math.h>`, `vfsserv`, and `pipeserv` ({need}`SYS_LIBC_0001`).
```

```{swr} Give POSIX.1-2024 XCU bc and m4 language utilities
:id: SWR_LIBC_0026
:status: active
:posix: XCU/bc, XCU/m4 (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0049

User space must give the Ring 3 arbitrary-precision calculator `bc` (`-l`) and
macro processor `m4` (`-D`, `-U`, `-s`) with `libc`, `vfsserv`, and `pipeserv`
({need}`SYS_LIBC_0001`).
```

```{swr} Give POSIX.1-2024 XCU format, log, terminal, and user utilities
:id: SWR_LIBC_0027
:status: active
:posix: XCU/uuencode, XCU/uudecode, XCU/logger, XCU/tput, XCU/tabs, XCU/mesg
:derives: SYS_LIBC_0001
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0050

User space must give isolated Ring 3 utilities `uuencode`, `uudecode`, `logger`,
`tput`, `tabs`, `mesg`, `write`, and `newgrp` with `libc`, `vfsserv`, and
`ttyserv` ({need}`SYS_LIBC_0001`).
```

```{swr} Give POSIX.1-2024 XCU schedule, print, and mail utilities
:id: SWR_LIBC_0028
:status: active
:posix: XCU/at, XCU/batch, XCU/crontab, XCU/lp, XCU/mailx (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0051

User space must give isolated Ring 3 utilities `at`, `batch`, `crontab`, `lp`,
and `mailx` with `libc` and `vfsserv` ({need}`SYS_LIBC_0001`).
```

```{swr} Give XSI syslog, crypt, time, uio, and OpenSSH libc APIs
:id: SWR_LIBC_0029
:status: active
:posix: XBD/syslog.h, XBD/sys/time.h, XBD/sys/uio.h, XSH/crypt (XSI)
:derives: SYS_LIBC_0001
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0053

`libc` must give `<syslog.h>`, `<sys/time.h>`, `<sys/uio.h>`, `crypt`,
`getrusage`, `setpwent`/`getpwent`/`endpwent`, `setgrent`/`getgrent`/`endgrent`,
and `setreuid`/`setregid`/`setresuid`/`setresgid`. It must also give OpenSSH
compatibility helpers (`vsyslog`, `gettimeofday`, `futimes`, `setgroups`,
`initgroups`, `getgrouplist`, `daemon`, `chroot`) behind feature macros
({need}`SYS_LIBC_0001`).
```

```{swr} Give compiled Ring 3 sysroot zlib (libz.a and zlib.h)
:id: SWR_LIBC_0030
:status: active
:derives: SYS_LIBC_0001
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0055

The CMake build must download and compile `zlib` for Ring 3 into the sysroot
(`libz.a`, `<zlib.h>`, and `<zconf.h>`) and must not keep upstream source in
git. It must give one-shot compression, stream `deflate` and `inflate`, gzip
format, `gz*` file I/O, and `crc32`/`adler32` checksums ({need}`SYS_LIBC_0001`).
```

```{swr} Give compiled Ring 3 sysroot OpenSSL (libcrypto and libssl)
:id: SWR_LIBC_0031
:status: active
:derives: SYS_LIBC_0001
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0056

The CMake build must download and compile OpenSSL for Ring 3 into the sysroot
(`libcrypto.a`, `libssl.a`, and `<openssl/*.h>`) and must not keep upstream
source in git. It must give `/dev/urandom` seed input, SHA-256, AES-GCM, RSA,
ECDSA, Ed25519, X.509 certificates, and TLS 1.3 ({need}`SYS_LIBC_0001`).
```

```{swr} Give the freestanding Ring 3 dynamic linker /boot/ld.so
:id: SWR_LIBC_0032
:status: active
:derives: SYS_PROC_0001
:traces: ADR_0057, BDR_0003, BDR_0004

The freestanding `/boot/ld.so` must relocate itself and load `DT_NEEDED`
libraries through `/dev/vfs`. It must examine `LD_LIBRARY_PATH` before the
`/boot`, `/lib`, and `/usr/lib` defaults. It must do the machine relocations
from `sys/arch/reloc.h` (`R_X86_64_*` and `R_AARCH64_*`). It must obey W^X for
each `PT_LOAD`. It must do `DT_INIT` and `DT_INIT_ARRAY`. It must go to
`AT_ENTRY` with the initial stack ({need}`SYS_PROC_0001`).
```

```{swr} Give the shared libc.so and send dlfcn calls to ld.so
:id: SWR_LIBC_0033
:status: active
:derives: SYS_LIBC_0001
:traces: ADR_0059, BDR_0003, BDR_0004

The build must make a `-fPIC` shared `libc.so.<VERSION>` with soname
`libc.so.<MAJOR>` and versioned symbolic links in the Ring 3 sysroot. It must
pack `libc.so.<MAJOR>` in `boot.tar` beside static `libc.a`. Dynamic executables
must link as `ET_DYN` PIE images with `PT_INTERP=/boot/ld.so`. The linker script
must keep the ELF header and program header table in the first `R-X` segment.
When `libc` operates as a shared library, `dlopen`, `dlsym`, `dlclose`, and
`dladdr` must send calls to `/boot/ld.so`. The dynamic linker must obey W^X and
give error status, and `dlerror` must stay thread-local ({need}`SYS_LIBC_0001`).
```

```{swr} Give the shared sysroot zlib (libz.so.1)
:id: SWR_LIBC_0034
:status: active
:derives: SYS_LIBC_0001
:traces: BDR_0003, BDR_0004, ADR_0055, ADR_0059

The CMake build must make a shared `libz.so.1` with soname `libz.so.1` with
static `libz.a`. It must install `libz.so.1` and a `libz.so` symbolic link in
the Ring 3 sysroot and include `libz.so.1` in `boot.tar`. Ring 3 executables
must link against `libz.so.1` as an `ET_DYN` `DT_NEEDED` dependency of the
process ({need}`SYS_LIBC_0001`).
```

```{swr} Supply the shared sysroot OpenSSL (libcrypto.so.3 and libssl.so.3)
:id: SWR_LIBC_0035
:status: active
:derives: SYS_LIBC_0001
:traces: BDR_0003, BDR_0004, ADR_0056, ADR_0059

The CMake build must make shared `libcrypto.so.3` and `libssl.so.3` with sonames
`libcrypto.so.3` and `libssl.so.3` with static `libcrypto.a` and `libssl.a`. It
must not keep upstream source in git. It must install both shared libraries and
their `libcrypto.so` and `libssl.so` symbolic links in the Ring 3 sysroot and
include them in `boot.tar`. Ring 3 executables must link against them as
`ET_DYN` `DT_NEEDED` dependencies of the process ({need}`SYS_LIBC_0001`).
```

```{swr} Give the ldd trace mode of /boot/ld.so
:id: SWR_LIBC_0036
:status: active
:derives: SYS_LIBC_0001
:traces: WDR_0012, BDR_0003, BDR_0004, ADR_0059

`/boot/ld.so` must operate in ldd trace mode when `argv[0]` ends in `ldd` or the
environment sets `LD_TRACE_LOADED_OBJECTS=1`. It must find `DT_NEEDED` libraries
across `/etc/ld.so.conf` and the `/boot`, `/lib`, and `/usr/lib` defaults. It
must map each library, write `libname => /path (0xaddr)`, and exit without
giving control to `AT_ENTRY` ({need}`SYS_LIBC_0001`).
```

```{swr} Give native /usr/sbin/ldconfig for DT_SONAME symlinks
:id: SWR_LIBC_0037
:status: active
:derives: SYS_LIBC_0001
:traces: WDR_0012, BDR_0003, BDR_0004, ADR_0059

The build must give native `/usr/sbin/ldconfig` linked dynamically to `libc.so`.
It must read `/etc/ld.so.conf` and the `/boot`, `/lib`, and `/usr/lib` defaults,
read `DT_SONAME` from each shared library, and make missing `<dir>/<soname>`
symbolic links. It must exit with status 0 ({need}`SYS_LIBC_0001`).
```

```{swr} Give /usr/bin/getent, /etc/nsswitch.conf, and C.UTF-8 locale
:id: SWR_LIBC_0038
:status: active
:derives: SYS_LIBC_0001
:traces: WDR_0012, BDR_0003, BDR_0004

The build must give native `/usr/bin/getent` linked dynamically to `libc.so`. It
must look up and enumerate `passwd`, `group`, `hosts`, `services`, and
`protocols` entries through `libc` NSS functions. `vfsserv` must install
`/etc/nsswitch.conf` with small `files` defaults. `libc` (`libc.so` and
`libc.a`) must operate with `C` and `C.UTF-8` in `setlocale` and `nl_langinfo`
without external `LC_*` files in `boot.tar` ({need}`SYS_LIBC_0001`).
```

```{swr} Give IANA tzcode (zic, zdump, tzselect) for Ring 3
:id: SWR_LIBC_0039
:status: active
:derives: SYS_LIBC_0001
:traces: WDR_0012, BDR_0003, BDR_0004, ADR_0054

The CMake build must download and compile public-domain IANA `tzcode` for Ring
3. It must link `zic` and `zdump` dynamically to `libc.so`. It must install
`zic`, `zdump`, `tzselect`, and `tzdata` files into the Ring 3 sysroot and
`boot.tar`. The repository must not keep upstream source in git
({need}`SYS_LIBC_0001`).
```

```{swr} Give libarchive bsdtar (tar) for Ring 3
:id: SWR_LIBC_0040
:status: active
:derives: SYS_LIBC_0001
:traces: WDR_0012, BDR_0003, BDR_0004, ADR_0054

The CMake build must download and compile `libarchive` `bsdtar` for Ring 3. It
must link `tar` dynamically to `libc.so` and `libz.so.1`. It must install
`/usr/bin/tar` into the Ring 3 sysroot and `boot.tar`. The repository must not
keep upstream source in git ({need}`SYS_LIBC_0001`).
```

```{swr} Give the static arm64 libc runtime for Ring 3 tests
:id: SWR_LIBC_0041
:status: active
:derives: SYS_LIBC_0001
:traces: ADR_0024, WDR_0011

The `arm64` build must compile a static `libc.a` with the `AArch64` runtime:
`crt0.S` (`_start` and `__sigreturn_trampoline`), `setjmp.S` (`AAPCS64`
callee-saved state with `d8` to `d15`), `fenv.c` (`FPCR`/`FPSR`), and
`math_arch.c` (scalar `FP/SIMD` rounding, `FMA`, `sqrt`, and binary128 bit
layouts). It must link the freestanding compiler-rt `fp128` builtins archive
into static user executables. It must pack the static `heaptest`, `mathtest`,
and `simdtest` images into the `arm64` `boot.tar` ({need}`SYS_LIBC_0001`).

The `arm64` build must also build the dynamic loader stage. It must link
`ldso_start.S` (`_start` and `ldso_jump`), a `libc.so` with the builtins
archive, and the `ldd` and `ldconfig` `boot.tar` entries.
`arch_icache_sync_range()` must do `CTR_EL0` line-size `dc cvau` and `ic ivau`
maintenance with `dsb ish` and `isb` barriers. The `arm64` `boot.tar` must carry
the `dlsoctest`, `dynlibctest`, and `lddtest` images ({need}`SYS_LIBC_0001`,
{need}`SYS_PROC_0001`).
```

```{swr} Link the arm64 sh and bin/ utilities dynamically against libc.so
:id: SWR_LIBC_0042
:status: active
:derives: SYS_LIBC_0001
:traces: ADR_0024, WDR_0011

The `arm64` build must link `sh` and every `bin/` utility as an `ET_DYN` `PIE`
executable with `PT_INTERP` `/boot/ld.so` and `DT_NEEDED` `libc.so.<MAJOR>`.
Each image must use the `AAELF64` layout with `EM_AARCH64`, 4 KiB load
alignment, and no `DT_TEXTREL`. The `arm64` `boot.tar` must carry the dynamic
loader, `libc.so.<MAJOR>`, the core servers, `sh`, the utilities, and the
`shtest`, `utilstest`, `jobtest`, and `stresstest` images. The arm64 build must
gate the unported `blkdrv`, `netserv`, `smptest`, and Group A ports in CMake
({need}`SYS_LIBC_0001`, {need}`SYS_PROC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU cat utility
:id: SWR_LIBC_0043
:status: active
:posix: XCU/cat (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `cat` utility. It must read input files
in sequence and write their bytes to `stdout` in the same sequence. It must
support the `-u` option, `file` operands, `-` `stdin` operands, and the
`V1_chap08` environment variables with a `>0` exit status on errors
({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU dot special built-in utility
:id: SWR_LIBC_0044
:status: active
:posix: XCU/dot (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003

The `sh` shell must give the `.` special built-in utility. It must read and
execute commands from `file` in the active shell environment. It must take one
operand, accept no options, and support `return` inside the sourced file. It
must find `file` through the `PATH` environment variable when `file` holds no
slash. The exit status must be the status of the last command in `file`, with
`>0` for a missing operand or an unopenable `file` ({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU colon special built-in utility
:id: SWR_LIBC_0045
:status: active
:posix: XCU/colon (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003

The `sh` shell must give the `:` special built-in utility. It must expand each
argument token and exit with status `0` without using the expansion results or
running any command. Side effects inside the expansions must still take effect.
The utility must take no options and produce no output ({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU alias regular built-in utility
:id: SWR_LIBC_0046
:status: active
:posix: XCU/alias (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003

The `sh` shell must give the `alias` regular built-in utility. It must create or
redefine aliases with `alias-name=string` operands and write the values of
existing aliases to `stdout`. It must take no options and must accept `--` as
the end of options. The output format must be `%s=%s\n` with the value quoted
for reinput to the shell. The exit status must be `0` on success and `>0` when a
`name` operand has no alias definition ({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU basename utility
:id: SWR_LIBC_0047
:status: active
:posix: XCU/basename (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `basename` utility. It must remove the
directory prefix from the `string` operand, remove a matching `suffix` operand,
and write the result to `stdout` in the `%s\n` format. It must accept no options
except the `--` terminator and must honor the `V1_chap08` environment variables.
The exit status must be `0` on success and `>0` on any error
({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU dirname utility
:id: SWR_LIBC_0048
:status: active
:posix: XCU/dirname (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `dirname` utility. It must strip the
trailing filename component from the `string` operand and write the directory
portion to `stdout` in the `%s\n` format. It must accept no options except the
`--` terminator and must honor the `V1_chap08` environment variables. The exit
status must be `0` on success and `>0` on any error ({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU cmp utility
:id: SWR_LIBC_0049
:status: active
:posix: XCU/cmp (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `cmp` utility. It must compare two
input files byte by byte, and the default mode reports the first difference. The
`-l` option reports each difference and `-s` reports nothing. A `-` operand
selects `stdin`. It must honor the `V1_chap08` environment variables. The exit
status must be `0` when the files are identical, `1` when they differ, and `>1`
on any error ({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU cksum utility
:id: SWR_LIBC_0050
:status: active
:posix: XCU/cksum (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `cksum` utility. It must write a CRC-32
value, octet count, and pathname for each input file in the `"%u %d %s\n"`
format. It must omit the pathname when it reads `stdin` without file operands,
and a `-` operand selects `stdin`. It must honor the `V1_chap08` environment
variables. The exit status must be `0` on success and `>0` on any error
({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU comm utility
:id: SWR_LIBC_0051
:status: active
:posix: XCU/comm (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `comm` utility. It must compare two
sorted input files line by line and write three output columns. The columns
carry lines unique to `file1`, lines unique to `file2`, and lines common to both
files. The `-1`, `-2`, and `-3` options suppress one column each, and a `-`
operand selects `stdin`. It must honor the `V1_chap08` environment variables.
The exit status must be `0` on success and `>0` on any error
({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU cut utility
:id: SWR_LIBC_0052
:status: active
:posix: XCU/cut (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `cut` utility. It must write selected
byte, character, and delimiter-separated field ranges from each input line. The
`-b`, `-c`, and `-f` options select one range list each. The `-d` option sets a
one-byte field delimiter, `-s` suppresses lines without a delimiter, and `-n`
applies to `-b`. A `-` operand selects `stdin` and the utility must honor the
`V1_chap08` environment variables. The exit status must be `0` on success and
`>0` on any error ({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU env utility
:id: SWR_LIBC_0053
:status: active
:posix: XCU/env (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `env` utility. It must modify the
process environment from `name=value` operands and invoke `utility` with the
modified environment. The `-i` option must ignore the inherited environment. A
`PATH` operand must set the search path for `utility`. Without a utility
operand, `env` must write each environment pair to `stdout` in the `"%s=%s\n"`
format, and it must honor the `V1_chap08` environment variables. The exit status
must be `0` on success and `>0` on any error ({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU expand utility
:id: SWR_LIBC_0054
:status: active
:posix: XCU/expand (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `expand` utility. It must replace each
horizontal tab with spaces to the next default 8-column stop or a custom tab
stop. The `-t` option sets a uniform tab width or a strictly increasing tab stop
list. A `-` operand selects `stdin` and the utility must honor the `V1_chap08`
environment variables. The exit status must be `0` on success and `>0` on any
error ({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU false utility
:id: SWR_LIBC_0055
:status: active
:posix: XCU/false (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `false` utility. It must perform no
action and ignore every operand and the `V1_chap08` environment variables. It
must read no `stdin` data and write no `stdout` or `stderr` output. The exit
status must always be `1` ({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU head utility
:id: SWR_LIBC_0056
:status: active
:posix: XCU/head (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `head` utility. It must copy the first
`number` lines or bytes of each input file. The `-c` option counts bytes and the
`-n` option counts lines, and the default count is 10 lines. A `-` operand
selects `stdin` and the utility must honor the `V1_chap08` environment
variables. The exit status must be `0` on success and `>0` on any error
({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU paste utility
:id: SWR_LIBC_0057
:status: active
:posix: XCU/paste (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `paste` utility. It must join the
corresponding lines of its `file` operands with delimiters from the `-d list`
option. The default delimiter must be a tab, and the `-s` option must join all
lines of each file into one line. An empty file must give a newline-only output
line, and end-of-file on one input must act as empty lines. A `-` operand must
select `stdin` and must read it circularly for each instance. The utility must
honor the `V1_chap08` environment variables, and the exit status must be `0` on
success and `>0` on any error ({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU tee utility
:id: SWR_LIBC_0058
:status: active
:posix: XCU/tee (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `tee` utility. It must copy `stdin`
unbuffered to `stdout` and to each `file` operand. The `-a` option must append
the copy and the default must truncate each output file. The `-i` option must
ignore `SIGINT`, and a `-` operand must name a literal file. The utility must
support at least 13 simultaneous output files, honor the `V1_chap08` environment
variables, and continue the copy after a single file error. The exit status must
be `0` on success and `>0` on any error ({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU uniq utility
:id: SWR_LIBC_0059
:status: active
:posix: XCU/uniq (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `uniq` utility. It must report or
filter adjacent duplicate lines, with `-c` counts, `-d` repeated lines, and `-u`
single lines. The `-f fields` and `-s char` options must skip comparison keys
with `mbrtowc()` character decoding. The comparison must honor `LC_COLLATE`. The
utility must support the `input_file` and `output_file` operands, `stdin`
through the `-` operand, and the `V1_chap08` environment variables. The exit
status must be `0` on success and `>0` on any error ({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU unexpand utility
:id: SWR_LIBC_0060
:status: active
:posix: XCU/unexpand (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `unexpand` utility. It must convert
leading blank characters into the maximum tabs and the minimum spaces for the
same column positions. The `-a` option converts every run of two or more blanks,
and the `-t` option sets the tab stops and implies `-a`. A single space must not
become a tab. The `-` operand selects `stdin` and the utility must honor the
`V1_chap08` environment variables. The exit status must be `0` on success and
`>0` on any error ({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU wc utility
:id: SWR_LIBC_0061
:status: active
:posix: XCU/wc (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `wc` utility. It must count lines,
whitespace-separated words, and bytes or characters for each input. The `-l`,
`-w`, and `-c` options each select one count. The `-m` option selects locale
character counts with `mbrtowc()` decoding. The `-c` and `-m` options must
exclude each other.

The utility must print a `total` row for multiple operands and support `stdin`
through the `-` operand. It must continue after a single input error and honor
the `V1_chap08` environment variables. The exit status must be `0` on success
and `>0` on any error ({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU split utility
:id: SWR_LIBC_0062
:status: active
:posix: XCU/split
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `split` utility. It must divide an
input into output files of the `-l` line count or the `-b` byte size with `k`
and `m` multipliers. The `-a` option must set the lowercase base-26 suffix width
and the default suffix length must be two.

An empty input must create no output file and a final partial line must stay in
the last output file. The utility must support `stdin` through the `-` operand
and reject a prefix that exceeds the name limit. It must honor the `V1_chap08`
environment variables. The exit status must be `0` on success and `>0` on any
error ({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU tail utility
:id: SWR_LIBC_0063
:status: active
:posix: XCU/tail
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `tail` utility. It must write the final
lines or bytes of its input. The `-n` option selects a line count and the `-c`
option selects a byte count. A `+N` count starts at line or byte `N` and the `N`
and `-N` counts select the last `N` lines or bytes. The default count must be 10
lines and the last count option must win.

The `-f` option must follow appended data in a regular file or a named FIFO. It
must ignore `-f` when `stdin` is a pipe with no `file` operand. The utility must
support one `file` operand and `stdin` through the `-` operand. It must honor
the `V1_chap08` environment variables. The exit status must be `0` on success
and `>0` on any error ({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU tr utility
:id: SWR_LIBC_0064
:status: active
:posix: XCU/tr
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `tr` utility. It must translate
characters from `string1` to `string2`, delete characters of `string1`, and
squeeze runs of repeated characters. The `-d` and `-s` options select the delete
and squeeze forms, and the `-c` and `-C` options select the complement of
`string1`. Set specifications must support backslash escapes, character ranges,
character classes, equivalence classes, and the repeat notations of `string2`.
The utility must honor the `V1_chap08` environment variables. The exit status
must be `0` on success and `>0` on any error ({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU uname utility
:id: SWR_LIBC_0065
:status: active
:posix: XCU/uname
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `uname` utility. It must print the
selected `sysname`, `nodename`, `release`, `version`, and `machine` fields on
one line in that fixed order. The `-a` option must select all fields like
`-mnrsv`, and the no-option form must print `sysname` like `-s`. The utility
must take no operands and must honor the `V1_chap08` environment variables. The
exit status must be `0` on success and `>0` on any error
({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU sleep utility
:id: SWR_LIBC_0066
:status: active
:posix: XCU/sleep
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `sleep` utility. It must suspend the
calling process for the whole seconds in the `time` operand via `nanosleep()`.
The `time` operand must be a non-negative decimal integer of ASCII digits only,
and the utility must reject signs, fractions, suffixes, and overflow. A
delivered `SIGALRM` must end the sleep with exit status `0` unless the inherited
disposition is `SIG_IGN`. The utility must honor the `V1_chap08` environment
variables. The exit status must be `0` on success and `>0` on any error
({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU tsort utility
:id: SWR_LIBC_0067
:status: active
:posix: XCU/tsort
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `tsort` utility. It must read node
pairs from the `file` operand, the `-` operand, or `stdin` and write a linear
ordering that follows all edges. A self-pair must record the node without a
dependency edge, and duplicate edges must count once.

An odd token count must give a diagnostic, empty `stdout`, and exit status `1`.
A cycle must give a diagnostic that names the nodes inside the cycle, break the
cycle deterministically, and emit every node once. Without the `-w` option, a
cycle must give exit status `1`. The `-w` option must set the exit status to the
number of cycles found, up to the implementation maximum of `124`. The utility
must honor the `V1_chap08` environment variables. The exit status must be `0` on
success and `>0` on any error ({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU true utility
:id: SWR_LIBC_0068
:status: active
:posix: XCU/true (BASE)
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `true` utility. It must perform no
action and ignore every operand and the `V1_chap08` environment variables. It
must read no `stdin` data and write no `stdout` or `stderr` output. The exit
status must always be `0` ({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU tty utility
:id: SWR_LIBC_0069
:status: active
:posix: XCU/tty
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `tty` utility. It must write the
terminal pathname of `stdin` in the format `"%s\n"`, or `not a tty\n` when
`stdin` is not a terminal. The utility must examine `stdin` and read no input
data from it, and it must reject any option and any operand with a usage
diagnostic. The utility must honor the `V1_chap08` environment variables. The
exit status must be `0` for a terminal, `1` for a non-terminal `stdin`, and `>1`
on any error ({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU readlink utility
:id: SWR_LIBC_0070
:status: active
:posix: XCU/readlink
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `readlink` utility. It must write the
raw contents of the `file` operand symbolic link to `stdout` and must not follow
the link. The `-n` option must suppress the trailing newline. The utility must
grow its buffer for a long link target without truncation. It must honor the
`V1_chap08` environment variables. The exit status must be `0` for success and
`1` for any error ({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU realpath utility
:id: SWR_LIBC_0071
:status: active
:posix: XCU/realpath
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `realpath` utility. It must write the
canonical absolute pathname of the `file` operand to `stdout`. The `-E` option
must allow a missing final component and must expand the final symbolic links.
The `-e` option must require every component to exist, and the last option given
must determine the behavior. The utility must honor the `V1_chap08` environment
variables. The exit status must be `0` for success and `1` for any error
({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU rmdir utility
:id: SWR_LIBC_0072
:status: active
:posix: XCU/rmdir
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `rmdir` utility. It must remove each
empty `dir` operand in the order given on the command line. The `-p` option must
remove the operand directory and then each empty parent pathname component. The
`--` form must end option processing. The utility must honor the `V1_chap08`
environment variables. The exit status must be `0` for success and `1` for any
error ({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU mkdir utility
:id: SWR_LIBC_0073
:status: active
:posix: XCU/mkdir
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `mkdir` utility. It must create each
`dir` operand in the order given on the command line. The `-m` option must set
the permission bits of each new directory to an octal or symbolic mode operand.
The `-p` option must create missing intermediate pathname components and must
ignore existing directories. The `--` form must end option processing, and the
utility must honor the `V1_chap08` environment variables. The exit status must
be `0` for success and `1` for any error ({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU mkfifo utility
:id: SWR_LIBC_0074
:status: active
:posix: XCU/mkfifo
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `mkfifo` utility. It must create each
`file` operand as a FIFO special file in the order given on the command line.
Without `-m`, each FIFO must get mode `0666` masked by the process `umask`. The
`-m` option must set the permission bits to an octal or symbolic mode operand
relative to an assumed initial mode of `a=rw`. The `--` form must end option
processing, and the utility must honor the `V1_chap08` environment variables.
The exit status must be `0` for success and `1` for any error
({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU pathchk utility
:id: SWR_LIBC_0075
:status: active
:posix: XCU/pathchk
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `pathchk` utility. It must check each
`pathname` operand in the order given on the command line. The default checks
must use the underlying file system, and the `-p` option must check the portable
limits and character set instead. The `-P` option must reject an empty pathname
and components that start with a hyphen. The `--` form must end option
processing, and the utility must honor the `V1_chap08` environment variables.
The exit status must be `0` for success and `1` for any error
({need}`SYS_LIBC_0001`).
```

```{swr} Give the POSIX.1-2024 XCU logname utility
:id: SWR_LIBC_0076
:status: active
:posix: XCU/logname
:derives: SYS_LIBC_0001
:traces: BDR_0003

User space must give the isolated Ring 3 `logname` utility. It must write the
login name from `getlogin()` to `stdout` as one line. It must reject every
option and operand with a usage diagnostic. The `--` form must end option
processing with zero operands. The utility must honor the `V1_chap08`
environment variables. The exit status must be `0` for success and `1` for any
error ({need}`SYS_LIBC_0001`).
```

```{swr} Give POSIX.1-2024 FSC fsync and the vfsserv durable ext2 flush path
:id: SWR_LIBC_0077
:status: active
:posix: XSH/fsync (FSC)
:derives: SYS_LIBC_0001
:traces: ADR_0060, BDR_0003

`libc` must give the `fsync` cancellation point in `<unistd.h>`. It must reject
invalid descriptors with `EBADF` and non-syncable descriptors with `EINVAL`.
`vfsserv` must commit ext2 data blocks, inode metadata, and filesystem metadata
to `/dev/blk`, and issue `BLK_OP_FLUSH` on `fsync` ({need}`SYS_LIBC_0001`).

`fsync` must return success for `tmpfs` and `bootfs` regular files and
directories. `aio_fsync` must run `fsync` on the AIO worker thread in FIFO
submission order and reject read-only descriptors with `EBADF`.
```

```{swr} Give the POSIX.1-2024 XSI wcwidth and wcswidth interfaces
:id: SWR_LIBC_0078
:status: active
:posix: XSH/wcwidth, XSH/wcswidth
:derives: SYS_LIBC_0001
:traces: ADR_0060, BDR_0003

`libc` must give the `wcwidth` and `wcswidth` functions in `<wchar.h>`. Each
function must follow the active `LC_CTYPE` locale (`C` or `C.UTF-8`) and return
the column count of its wide character argument or string. `wcwidth` must return
`0` for `L'\0'` and `-1` for any code that is not printable in the active
locale. `wcswidth` must inspect at most `n` wide characters, stop at `L'\0'`,
and return `-1` when an inspected character is not printable. Neither function
must change `errno` ({need}`SYS_LIBC_0001`).
```

```{swr} Provide standalone microkernel-dev Debian SDK and versioned libraries
:id: SWR_LIBC_0079
:status: active
:derives: SYS_LIBC_0001
:traces: ADR_0067, ADR_0024, ADR_0059

The build system must read the project version from `config/PROJECT_VERSION`. It
must keep native microkernel ABI headers under top-level `include/` with zero
Clang internal headers in the sysroot. Every built static and shared library
must install with its full version filename and relative minor, major, and raw
symbolic links. Shared `libc` must use `DT_SONAME` `libc.so.<MAJOR>`. CPack must
produce versioned, per-target `Architecture: all` host `.deb` SDK packages
(`microkernel-dev-<arch>_<ver>_all.deb` with the user manual under
`/usr/share/doc/`, plus optional `microkernel-ports-dev-<arch>_<ver>_all.deb`)
that build standalone Ring 3 servers out of tree ({need}`SYS_LIBC_0001`,
{need}`ADR_0067`).
```

[xbd-13]:
  https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/V1_chap13.html
[xbd-14]:
  https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/V1_chap14.html
[xsh-02]:
  https://pubs.opengroup.org/onlinepubs/9799919799/functions/V2_chap02.html
[hdr-unistd]:
  https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/unistd.h.html
[hdr-errno]:
  https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/errno.h.html
[fn-getent]:
  https://pubs.opengroup.org/onlinepubs/9799919799/functions/getentropy.html
