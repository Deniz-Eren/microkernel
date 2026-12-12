# Components — LIBC

The `LIBC` domain includes internal specifications for the Ring 3 C runtime and
thread-local `errno` storage.

```{comp} Freestanding crt0, primary C helpers, and syscall wrappers
:id: COMP_LIBC_0001
:status: active
:refines: ARC_LIBC_0001, ICD_LIBC_0001, ICD_LIBC_0002
:satisfies: SWR_LIBC_0001, SWR_LIBC_0003, SWR_LIBC_0004

`libc/arch/x86-64/crt0.S` and `libc/src/` (`start.c`, `stdio.c`, `stdlib.c`,
`string.c`, `unistd.c`) give Ring 3 startup, `__sigreturn_trampoline`, recursive
`<stdio.h>` stream mutexes, heap, string helpers, and `errno` wrappers
({need}`ICD_LIBC_0001`, {need}`ICD_LIBC_0002`, {need}`ARC_LIBC_0001`).
```

```{comp} Lock-free TID-indexed thread-local errno storage
:id: COMP_LIBC_0002
:status: active
:refines: ARC_LIBC_0001, ICD_LIBC_0003
:satisfies: SWR_LIBC_0003

`libc/src/errno.c` puts `__errno_location()` on a 64-slot atomic table that uses
the kernel TID as an index. It gives lock-free, async-signal-safe `errno` for
each thread ({need}`ICD_LIBC_0003`, {need}`ARC_LIBC_0001`).
```

```{comp} ISO C17 and POSIX.1-2024 Unicode conversion and Base extensions
:id: COMP_LIBC_0003
:status: active
:posix: XSH/getentropy (BASE), XSH/strlcpy (CX), XBD/uchar.h (CX)
:refines: ARC_LIBC_0001, ICD_LIBC_0004
:satisfies: SWR_LIBC_0005

`libc/src/uchar.c` changes UTF-8 to and from UTF-16/UTF-32 with surrogate-pair
operations and `EILSEQ` checks. `string.c`, `stdlib.c`, and `unistd.c` give
`strlcpy`, `strlcat`, `reallocarray`, `secure_getenv`, and `getentropy` with
`SYS_GETENTROPY` ({need}`ICD_LIBC_0004`, {need}`SWR_LIBC_0005`).
```

```{comp} Buffered stdio streams, env changes, execvp, and C17 helpers
:id: COMP_LIBC_0004
:status: active
:posix: XBD/ctype.h (CX), XSH/fopen (CX), XSH/setenv (BASE), XSH/exec (BASE)
:refines: ARC_LIBC_0001, ICD_LIBC_0005
:satisfies: SWR_LIBC_0007

`libc/src/stdio.c` gives buffered `FILE` I/O (`fopen`, `fdopen`, `fclose`,
`fread`, `fwrite`, `fgets`, `fseeko`, `ftello`, `ungetc`, `vsnprintf`, `perror`)
with mutex-protected stream flush operations. `ctype.c`, `stdlib.c`, `string.c`,
and `unistd.c` give `<ctype.h>`, `<strings.h>`, `<inttypes.h>`, `__assert_fail`,
`setenv`, `unsetenv`, `execv`, `execvp`, `strdup`, `strstr`, and `strerror`
({need}`ICD_LIBC_0005`, {need}`SWR_LIBC_0007`).
```

```{comp} Ring 3 command shell and primary utilities for POSIX.1-2024 XCU
:id: COMP_LIBC_0005
:status: active
:posix: XCU/2 (BASE), XCU/read (BASE), XCU/set (BASE)
:refines: ARC_LIBC_0001, ICD_LIBC_0005
:satisfies: SWR_LIBC_0006

`bin/sh/main.c` gives a Ring 3 command shell (`sh`) with `-c`, script files,
interactive `isatty()` input, pipelines, redirections, `$'...'` syntax, `set -o
pipefail`, and `read -d`. `bin/utils/` gives `echo`, `cat`, `ls`, `true`,
`false`, and `test` ({need}`ICD_LIBC_0005`, {need}`SWR_LIBC_0006`).
```

```{comp} POSIX.1-2024 Base system utilities, setjmp, fnmatch, and getopt
:id: COMP_LIBC_0006
:status: active
:posix: XBD/sys/utsname.h (BASE), XBD/endian.h (BASE), XBD/sched.h (BASE)
:refines: ARC_LIBC_0001, ICD_LIBC_0006
:satisfies: SWR_LIBC_0008

`libc/src/` (`utsname.c`, `endian.c`, `sched.c`, `setjmp.c`, `fnmatch.c`,
`getopt.c`, `stdlib.c`, `time.c`, `vfs.c`) with `libc/arch/<arch>/setjmp.S`
(`x86-64` SysV and `arm64` `AAPCS64` with `d8` to `d15`) give `uname`, endian
conversions, `sched_yield`, `setjmp`/`sigsetjmp`, `times`, `fnmatch`, `atexit`,
`qsort`, `bsearch`, `getopt`, `alarm`, `rename`, `renameat`, and `realpath`
({need}`ICD_LIBC_0006`, {need}`SWR_LIBC_0008`).
```

```{comp} POSIX.1-2024 IEEE-754 environment and per-arch math library
:id: COMP_LIBC_0007
:status: active
:posix: XBD/fenv.h (CX), XBD/math.h (CX)
:refines: ARC_LIBC_0001, ICD_LIBC_0007
:satisfies: SWR_LIBC_0009

`libc/arch/<arch>/fenv.c` gives `<fenv.h>` `FE_*` modes and IEEE-754 error flags
through `MXCSR` and x87 control words (`x86-64`) or `FPCR`/`FPSR` (`arm64`).
`libc/arch/<arch>/math_arch.c` gives hardware `FMA`, `sqrt`, rounding, and
binary128 (`arm64`) or 80-bit (`x86-64`) long double bit layouts.
`libc/src/math_{basic,round,exp,trig}.c` gives `<math.h>` class, exponential,
logarithmic, `pow`, error, gamma, trigonometric, and hyperbolic functions
({need}`ICD_LIBC_0007`, {need}`SWR_LIBC_0009`).
```

```{comp} ISO C17 <threads.h> and Base signal, waitid, and semaphore modules
:id: COMP_LIBC_0008
:status: active
:posix: XBD/threads.h (CX), XSH/waitid (BASE), XSH/sem_open (BASE)
:refines: ARC_LIBC_0001, ICD_LIBC_0008
:satisfies: SWR_PROC_0012

`libc/src/threads.c` gives `<threads.h>` on `pthread_*`. `signal.c`, `wait.c`,
`unistd.c`, `stdio.c`, and `stdlib.c` give Base signal waits, `waitid`, `_Fork`,
`fexecve`, `popen`/`pclose`, and `system`. `pthread.c`, `sched.c`, and
`semaphore.c` give robust mutexes, LIFO `pthread_atfork`, `sched_*`, and
`MAP_SHARED` named semaphores ({need}`ICD_LIBC_0008`, {need}`SWR_PROC_0012`).
```

```{comp} Base stdio memory/scan streams, strtod*, aligned heap, and time
:id: COMP_LIBC_0009
:status: active
:posix: XBD/stdio.h (CX), XBD/stdlib.h (CX), XBD/string.h (CX), XBD/time.h (CX)
:refines: ARC_LIBC_0001, ICD_LIBC_0009
:satisfies: SWR_LIBC_0010

`libc/src/stdio.c` and `stdio_scanf.c` give `scanf*`, `getline`/`getdelim`,
`dprintf*`, `asprintf*`, `fmemopen`, `open_memstream`, `freopen`, and
`fgetpos`/`fsetpos`. `stdlib.c`, `stdlib_float.c`, `malloc.c`, and `string.c`
give `strtod*`, `atof`, `aligned_alloc`, `quick_exit`/`at_quick_exit`, `div*`,
`rand`/`srand`, `qsort_r`, `getsubopt`, `stpcpy`, `stpncpy`, `memmem`, and
`strerror_r`. `time.c` and `time_cal.c` give `time`, `difftime`, `clock`,
`timespec_get`, `gmtime*`, `localtime*`, `mktime`, `asctime*`, `ctime*`, and
`strftime` ({need}`ICD_LIBC_0009`, {need}`SWR_LIBC_0010`).
```

```{comp} Complex math library and Annex G complex multiply/divide helpers
:id: COMP_LIBC_0010
:status: active
:posix: XBD/complex.h (CX), XBD/tgmath.h (CX)
:refines: ARC_LIBC_0001, ICD_LIBC_0010
:satisfies: SWR_LIBC_0011

`libc/src/complex.c` gives all 66 `<complex.h>` manipulation, `cpow*`,
exponential, logarithmic, trigonometric, and hyperbolic functions on `<math.h>`.
`libc/src/complex_arith.c` gives Annex G `__mulsc3`, `__muldc3`, `__mulxc3`,
`__divsc3`, `__divdc3`, and `__divxc3` runtime helpers ({need}`ICD_LIBC_0010`,
{need}`SWR_LIBC_0011`).
```

```{comp} Ring 3 file timestamp, lgamma*, and timezone state components
:id: COMP_LIBC_0011
:status: active
:posix: XBD/sys_stat.h (CX), XBD/math.h (CX), XBD/time.h (CX)
:refines: ARC_LIBC_0001, ICD_LIBC_0011
:satisfies: SWR_LIBC_0012

`libc/src/vfs.c`, `servers/vfsserv/main.c`, and `bin/utils/touch.c` give
`futimens`, `utimensat`, and `VFS_OP_UTIMENS` with `ext2` persistence.
`libc/src/math_exp.c` gives Lanczos `lgamma`, `lgammaf`, and `lgammal`.
`libc/src/time_cal.c` gives `tzset` and `tzname[2]` with `TZ`
({need}`ICD_LIBC_0011`, {need}`SWR_LIBC_0012`).
```

```{comp} Ring 3 locale, multibyte, wctype, and primary wchar components
:id: COMP_LIBC_0012
:status: active
:posix: XBD/locale.h (CX), XBD/wchar.h (CX), XBD/wctype.h (CX)
:refines: ARC_LIBC_0001, ICD_LIBC_0012
:satisfies: SWR_LIBC_0013

`libc/src/locale.c` gives `C`/`C.UTF-8` locale control on `FS.base` TLS.
`libc/src/ctype.c`, `string.c`, and `time_cal.c` give `*_l` helpers, `strcoll*`,
and `strxfrm*`. `libc/src/wctype.c`, `wchar_mb.c`, `wchar_str.c`, and
`wchar_conv.c` give `<wctype.h>`, UTF-8 multibyte conversions, `wmem*`, `wcs*`,
`wcsto*`, `wcstoimax`/`wcstoumax`, and `wcsftime` ({need}`ICD_LIBC_0012`,
{need}`SWR_LIBC_0013`).
```

```{comp} Ring 3 wide-oriented stdio, *wprintf, *wscanf, and open_wmemstream
:id: COMP_LIBC_0013
:status: active
:posix: XBD/wchar.h (CX), XBD/stdio.h (CX)
:refines: ARC_LIBC_0001, ICD_LIBC_0013
:satisfies: SWR_LIBC_0014

`libc/src/stdio.c` gives stream orientation (`fwide`), wide character I/O
(`fgetwc*`, `fputwc*`, `getwc*`, `putwc*`, `ungetwc`), and `open_wmemstream`.
`libc/src/wchar_printf.c` gives `fwprintf`, `wprintf`, `swprintf`, and
`v*wprintf`. `libc/src/wchar_scanf.c` gives `fwscanf`, `wscanf`, `swscanf`, and
`v*wscanf` ({need}`ICD_LIBC_0013`, {need}`SWR_LIBC_0014`).
```

```{comp} Ring 3 regex, glob, and wordexp components
:id: COMP_LIBC_0014
:status: active
:posix: XBD/regex.h (CX), XBD/glob.h (CX), XBD/wordexp.h (CX)
:refines: ARC_LIBC_0001, ICD_LIBC_0014
:satisfies: SWR_LIBC_0015

`libc/src/regex.c` gives POSIX BRE/ERE compilation, pattern lookup, `regerror`,
and `regfree`. `libc/src/glob.c` gives `glob` and `globfree` with `opendir`,
`readdir`, `fnmatch`, and `lstat`/`stat`. `libc/src/wordexp.c` gives `wordexp`
and `wordfree` with shell delimiters, parameter and arithmetic expansion,
`popen`, `IFS` division, and `glob` ({need}`ICD_LIBC_0014`,
{need}`SWR_LIBC_0015`).
```

```{comp} Ring 3 i18n libc components and CLI utilities
:id: COMP_LIBC_0015
:status: active
:posix: XBD/langinfo.h, monetary.h, nl_types.h, iconv.h, libintl.h (BASE)
:refines: ARC_LIBC_0001, ICD_LIBC_0015
:satisfies: SWR_LIBC_0016

`libc/src/langinfo.c`, `monetary.c`, `iconv.c`, `nl_types.c`, and `libintl.c`
give all 25 Base i18n interfaces in Ring 3. `bin/utils/locale.c`, `localedef.c`,
`iconv.c`, `gencat.c`, `msgfmt.c`, `gettext.c`, and `ngettext.c` give the 7
POSIX.1-2024 i18n CLI utilities ({need}`ICD_LIBC_0015`, {need}`SWR_LIBC_0016`).
```

```{comp} Ring 3 ELF64 ET_DYN dynamic loader
:id: COMP_LIBC_0016
:status: active
:posix: XBD/dlfcn.h (BASE)
:refines: ARC_LIBC_0001, ICD_LIBC_0016
:satisfies: SWR_LIBC_0017

`libc/src/dlfcn.c` gives `dlopen`, `dlsym`, `dlclose`, `dlerror`, and `dladdr`
in Ring 3. In static executables, it maps `ET_DYN` shared objects through
`mmap`, does `x86-64` relocations, obeys W^X through `mprotect`, and does init
and fini functions. In dynamic executables, it sends calls to `/boot/ld.so`
through weak `ldso_dlopen`, `ldso_dlsym`, `ldso_dlclose`, and `ldso_dladdr`
exports (ADR_0059). It keeps thread-local `dlerror` state in `FS.base` TLS
({need}`ICD_LIBC_0016`, {need}`SWR_LIBC_0017`).
```

```{comp} Ring 3 modular POSIX.1-2024 XCU shell
:id: COMP_LIBC_0017
:status: active
:posix: XCU/2 (BASE), XCU/dot, XCU/colon, XCU/alias, XCU/command, XCU/getopts
:refines: ARC_LIBC_0001
:satisfies: SWR_LIBC_0018

`bin/sh/lexer.c`, `parser.c`, `expand.c`, `exec.c`, `builtins.c`, and `main.c`
give the Ring 3 command shell AST and compound commands. They also give deferred
expansions, here-documents, `<glob.h>` path expansion, `trap`, and all standard
POSIX.1-2024 built-in utilities ({need}`ARC_LIBC_0001`, {need}`SWR_LIBC_0018`).
```

```{comp} Ring 3 grep, sed, find, xargs, expr, and printf utilities
:id: COMP_LIBC_0018
:status: active
:posix: XCU/grep, XCU/sed, XCU/find, XCU/xargs, XCU/expr, XCU/printf (BASE)
:refines: ARC_LIBC_0001
:satisfies: SWR_LIBC_0019

`bin/utils/grep.c`, `sed.c`, `find.c`, `xargs.c`, `expr.c`, and `printf.c` give
regex lookup, stream edits, and directory traversal in Ring 3. They also give
NUL-safe argument groups, expression math, and formatted output
({need}`ARC_LIBC_0001`, {need}`SWR_LIBC_0019`).
```

```{comp} Ring 3 POSIX network socket dispatch, inet, if, and netdb library
:id: COMP_LIBC_0019
:status: active
:posix: XBD/netinet/in.h, netinet/tcp.h, arpa/inet.h, net/if.h, netdb.h (BASE)
:refines: ARC_LIBC_0001, ICD_LIBC_0017
:satisfies: SWR_LIBC_0020

`libc/src/socket.c` and `libc/src/fd.c` dispatch `AF_INET` and `AF_INET6`
sockets, `sendmsg`, `recvmsg`, `sockatmark`, and multi-server `ppoll`/`select`
through `/dev/net`. `libc/src/inet.c` and `libc/src/netdb.c` give endian
helpers, `inet_*`, active `/dev/net` `if_*` queries, `getaddrinfo`,
`getnameinfo`, `gai_strerror`, and `get*ent` ({need}`ICD_LIBC_0017`,
{need}`SWR_LIBC_0020`).
```

```{comp} Ring 3 sort, uniq, cut, tr, tail, tee, paste, join, cksum utilities
:id: COMP_LIBC_0020
:status: active
:posix: XCU/sort, XCU/uniq, XCU/cut, XCU/tr, XCU/tail, XCU/tee, XCU/paste
:refines: ARC_LIBC_0001
:satisfies: SWR_LIBC_0021

`bin/utils/sort.c`, `uniq.c`, `cut.c`, `tr.c`, `tail.c`, `tee.c`, `paste.c`,
`join.c`, and `cksum.c` give Ring 3 text-pipeline utilities. They give
multi-field sort, duplicate removal, field extraction, byte changes, stream
operations, and POSIX.1-2024 CRC-32 checksums ({need}`ARC_LIBC_0001`,
{need}`SWR_LIBC_0021`).
```

```{comp} Ring 3 diff, cmp, comm, and patch utilities
:id: COMP_LIBC_0021
:status: active
:posix: XCU/diff, XCU/cmp, XCU/comm, XCU/patch (BASE)
:refines: ARC_LIBC_0001
:satisfies: SWR_LIBC_0022

`bin/utils/cmp.c`, `comm.c`, `diff.c`, and `patch.c` compare byte and sorted
files, make LCS unified/context/usual/ed diffs, and do reversible patch edits in
Ring 3 ({need}`ARC_LIBC_0001`, {need}`SWR_LIBC_0022`).
```

```{comp} Ring 3 pax archive utility (ustar and cpio)
:id: COMP_LIBC_0022
:status: active
:posix: XCU/pax (BASE)
:refines: ARC_LIBC_0001
:satisfies: SWR_LIBC_0023

`bin/utils/pax.c` gives POSIX.1-2024 `pax` `list`, `read`, `write`, and `-rw`
`copy-pass` modes in Ring 3. It operates with `<tar.h>` `ustar` and `<cpio.h>`
ODC archives with `-s` regex path substitution ({need}`ARC_LIBC_0001`,
{need}`SWR_LIBC_0023`).
```

```{comp} Ring 3 split, format, and check utilities
:id: COMP_LIBC_0023
:status: active
:posix: XCU/split, XCU/csplit, XCU/fold, XCU/expand, XCU/unexpand, XCU/strings
:refines: ARC_LIBC_0001
:satisfies: SWR_LIBC_0024

`bin/utils/split.c`, `csplit.c`, `fold.c`, `expand.c`, `unexpand.c`,
`strings.c`, `tsort.c`, `file.c`, and `pr.c` give 9 Ring 3 XCU utilities. They
give file division, line-width limits, tab conversion, string read, topological
sort, file class checks, and paged output ({need}`ARC_LIBC_0001`,
{need}`SWR_LIBC_0024`).
```

```{comp} Ring 3 awk interpreter and ed line editor
:id: COMP_LIBC_0024
:status: active
:posix: XCU/awk, XCU/ed (BASE)
:refines: ARC_LIBC_0001
:satisfies: SWR_LIBC_0025

`bin/awk/` (`awk.h`, `lex.c`, `parse.c`, `eval.c`, `main.c`) gives the Ring 3
`awk` language with `<regex.h>` and `<math.h>`. `bin/utils/ed.c` gives the Ring
3 `ed` line editor with BRE addresses, substitution, global commands, and the
`u` command ({need}`ARC_LIBC_0001`, {need}`SWR_LIBC_0025`).
```

```{comp} Ring 3 bc calculator and m4 macro processor
:id: COMP_LIBC_0025
:status: active
:posix: XCU/bc, XCU/m4 (BASE)
:refines: ARC_LIBC_0001
:satisfies: SWR_LIBC_0026

`bin/bc/` (`bc.h`, `num.c`, `eval.c`, `main.c`) gives arbitrary-precision
decimal `bc` with `-l` math functions. `bin/utils/m4.c` gives the Ring 3 `m4`
macro processor with pushback expansion, `eval`, and diversions
({need}`ARC_LIBC_0001`, {need}`SWR_LIBC_0026`).
```

```{comp} Ring 3 format, log, terminal, and user utilities
:id: COMP_LIBC_0026
:status: active
:posix: XCU/uuencode, XCU/uudecode, XCU/logger, XCU/tput, XCU/tabs, XCU/mesg
:refines: ARC_LIBC_0001
:satisfies: SWR_LIBC_0027

`bin/utils/uuencode.c`, `uudecode.c`, `logger.c`, `tput.c`, `tabs.c`, `mesg.c`,
`write.c`, and `newgrp.c` give 8 Ring 3 XCU utilities. They give text format
changes, syslog entries, terminal control, user messages, and group changes
({need}`ARC_LIBC_0001`, {need}`SWR_LIBC_0027`).
```

```{comp} Ring 3 at, batch, crontab, lp, and mailx utilities
:id: COMP_LIBC_0027
:status: active
:posix: XCU/at, XCU/batch, XCU/crontab, XCU/lp, XCU/mailx (BASE)
:refines: ARC_LIBC_0001
:satisfies: SWR_LIBC_0028

`bin/utils/at.c`, `batch.c`, `crontab.c`, `lp.c`, and `mailx.c` give deferred
task queues, cron tables, print queues, and local `mbox` mail in Ring 3
({need}`ARC_LIBC_0001`, {need}`SWR_LIBC_0028`).
```

```{comp} Ring 3 syslog, crypt, uio, time, and OpenSSH libc modules
:id: COMP_LIBC_0028
:status: active
:posix: XSH/syslog, XSH/crypt, XSH/readv, XSH/writev, XSH/utimes (XSI)
:refines: ARC_LIBC_0001, ICD_LIBC_0018
:satisfies: SWR_LIBC_0029

`libc/src/syslog.c`, `libc/src/crypt.c`, `libc/src/uio.c`, `libc/src/cred.c`,
`libc/src/time.c`, `libc/src/vfs.c`, and `libc/src/unistd.c` give syslog output,
SHA-256 salted `crypt`, vector I/O, `getrusage`, `pw`/`gr` iterators, and
OpenSSH compatibility helpers ({need}`ICD_LIBC_0018`, {need}`SWR_LIBC_0029`).
```

```{comp} Ring 3 sysroot zlib build configuration (libz.a and zlib.h)
:id: COMP_LIBC_0029
:status: active
:refines: ARC_LIBC_0001
:satisfies: SWR_LIBC_0030

`cmake/zlib.cmake` downloads `zlib` `1.3.1` during the CMake build and makes
`zconf.h`. It installs `<zlib.h>` and `<zconf.h>` into the Ring 3 sysroot and
compiles `libz.a` for Ring 3 against `libc.a` ({need}`ARC_LIBC_0001`,
{need}`SWR_LIBC_0030`).
```

```{comp} Ring 3 sysroot OpenSSL build configuration (libcrypto and libssl)
:id: COMP_LIBC_0030
:status: active
:refines: ARC_LIBC_0001
:satisfies: SWR_LIBC_0031

`cmake/openssl.cmake`, `cmake/openssl_target.conf`, `cmake/build_openssl.sh`,
and `cmake/openssl_compat/` download OpenSSL `3.0.15` during the CMake build.
They compile `libcrypto.a` and `libssl.a` for Ring 3 and install `<openssl/*.h>`
into the Ring 3 sysroot ({need}`ARC_LIBC_0001`, {need}`SWR_LIBC_0031`).
```

```{comp} Freestanding Ring 3 dynamic linker (/boot/ld.so)
:id: COMP_LIBC_0031
:status: active
:refines: ARC_LIBC_0001
:satisfies: SWR_LIBC_0032

`libc/ldso/ldso.c` and `libc/arch/x86-64/ldso_start.S` give the freestanding
Ring 3 dynamic linker. They relocate from `PT_DYNAMIC`, load `DT_NEEDED`
libraries through `/dev/vfs`, find symbols in global scope, and obey W^X with
`VMProtect`. They do constructors and go to `AT_ENTRY` ({need}`ARC_LIBC_0001`,
{need}`SWR_LIBC_0032`).
```

```{comp} Shared libc.so and dynamic dlopen calls
:id: COMP_LIBC_0032
:status: active
:refines: ARC_LIBC_0001
:satisfies: SWR_LIBC_0033

The build makes a `-fPIC` shared `libc.so.<VERSION>` with soname
`libc.so.<MAJOR>` and relative minor, major, and raw symbolic links beside
versioned static `libc.a.<VERSION>` (`ADR_0067`). It includes the shared library
in the Ring 3 sysroot and boot image. It links dynamic executables against it
with a `FILEHDR PHDRS` linker script. The weak `ldso_dlopen`, `ldso_dlsym`,
`ldso_dlclose`, and `ldso_dladdr` exports of `/boot/ld.so` receive runtime
`dlopen`, `dlsym`, `dlclose`, and `dladdr` calls from shared `libc` (`ADR_0059`,
`ADR_0067`) ({need}`ARC_LIBC_0001`, {need}`SWR_LIBC_0033`).
```

```{comp} Shared sysroot zlib build (libz.so.1)
:id: COMP_LIBC_0033
:status: active
:refines: ARC_LIBC_0001
:satisfies: SWR_LIBC_0034

`cmake/zlib.cmake` compiles the `zlib` sources with `-fPIC` and links shared
`libz.so.1` with soname `libz.so.1` against `libc.so` for `x86-64` and `arm64`.
The `arm64` link pins 4 KiB maximum page size. It installs `libz.so.1` and the
`libz.so` symbolic link into the Ring 3 sysroot and includes `libz.so.1` in the
boot image. `tests/zlibtest` links as an `ET_DYN` PIE with
`PT_INTERP=/boot/ld.so` and `DT_NEEDED` `libz.so.1` and `libc.so`. The
`tests/boot/test_zlib.py` CTest checks the ELF machine, soname, and boot image
entry for each architecture ({need}`ARC_LIBC_0001`, {need}`SWR_LIBC_0034`).
```

```{comp} Shared sysroot OpenSSL build (libcrypto.so.3 and libssl.so.3)
:id: COMP_LIBC_0034
:status: active
:refines: ARC_LIBC_0001
:satisfies: SWR_LIBC_0035

`cmake/openssl_target.conf` defines the `microkernel-x86_64` and
`microkernel-aarch64` Configure targets with static and `-fPIC` variants. The
`microkernel-aarch64` targets use the portable no-asm `SIXTY_FOUR_BIT_LONG`
bignum build for the AAELF64 ABI. `cmake/build_openssl.sh` compiles a second
`-fPIC` archive set beside the static pass. `cmake/openssl.cmake` links shared
`libcrypto.so.3` against `libc.so` and shared `libssl.so.3` against
`libcrypto.so.3` and `libc.so`. It installs both libraries and their symbolic
links into the Ring 3 sysroot and the boot image. `tests/openssltest` links as
an `ET_DYN` PIE with `PT_INTERP=/boot/ld.so`, and `tests/boot/test_openssl.py`
checks the ELF ABI and packaging ({need}`ARC_LIBC_0001`, {need}`SWR_LIBC_0035`).
```

```{comp} ldd trace mode of the /boot/ld.so dynamic linker
:id: COMP_LIBC_0035
:status: active
:refines: ARC_LIBC_0001
:satisfies: SWR_LIBC_0036

`libc/ldso/ldso.c` gives the ldd trace mode. When `argv[0]` ends in `ldd` or
`LD_TRACE_LOADED_OBJECTS=1` is set, the loader reads `/etc/ld.so.conf`, maps
`DT_NEEDED` libraries, writes `libname => /path (0xaddr)`, and exits without
jumping to `AT_ENTRY` ({need}`ARC_LIBC_0001`, {need}`SWR_LIBC_0036`).
```

```{comp} Native /usr/sbin/ldconfig for DT_SONAME symlinks
:id: COMP_LIBC_0036
:status: active
:refines: ARC_LIBC_0001
:satisfies: SWR_LIBC_0037

`bin/utils/ldconfig.c` gives native `/usr/sbin/ldconfig` linked to `libc.so`. It
reads `/etc/ld.so.conf` and optional directory arguments, reads `DT_SONAME` from
shared libraries, makes missing `<dir>/<soname>` symbolic links, and exits with
status 0 ({need}`ARC_LIBC_0001`, {need}`SWR_LIBC_0037`).
```

```{comp} Native /usr/bin/getent for NSS database lookups
:id: COMP_LIBC_0037
:status: active
:refines: ARC_LIBC_0001
:satisfies: SWR_LIBC_0038

`bin/utils/getent.c` gives native `/usr/bin/getent` linked dynamically to
`libc.so`. It calls `getpwnam`, `getgrnam`, `getaddrinfo`, `getservbyname`, and
`getprotobyname` for key lookups and `getpwent`, `getgrent`, `gethostent`,
`getservent`, and `getprotoent` for full table enumeration. `vfsserv` installs
`/usr/bin/getent` as a symlink and `/etc/nsswitch.conf` with `files` defaults
({need}`ARC_LIBC_0001`, {need}`SWR_LIBC_0038`).
```

```{comp} Ring 3 sysroot IANA tzcode (zic, zdump, tzselect)
:id: COMP_LIBC_0038
:status: active
:refines: ARC_LIBC_0001
:satisfies: SWR_LIBC_0039

`cmake/tzcode.cmake` downloads public-domain IANA `tzcode` and `tzdata` `2025b`
during the CMake build for `x86-64` and `arm64`. It compiles `zic` and `zdump`
with `-DALL_STATE` as `ET_DYN` PIE executables linked to `libc.so`. It generates
`tzselect` for `/bin/sh`, compiles slim `TZif` zoneinfo files into
`/usr/share/zoneinfo`, and packs them into `boot.tar`. The `libc.tzcode` CTest
checks the `PT_INTERP` and `DT_NEEDED` ELF ABI for each architecture
({need}`ARC_LIBC_0001`, {need}`SWR_LIBC_0039`).
```

```{comp} Ring 3 sysroot libarchive bsdtar (tar)
:id: COMP_LIBC_0039
:status: active
:refines: ARC_LIBC_0001
:satisfies: SWR_LIBC_0040

`cmake/tar.cmake` downloads `libarchive` `3.8.2` during the CMake build for
`x86-64` and `arm64`. It compiles the `bsdtar` sources with `cmake/tar_config.h`
as one `ET_DYN` PIE executable linked to `libc.so` and `libz.so.1`. It installs
`/usr/bin/tar` into the Ring 3 sysroot, packs `tar` into `boot.tar`, and
`vfsserv` makes the `/usr/bin/tar` symbolic link to `/boot/tar`. The `libc.tar`
CTest checks the `PT_INTERP` and `DT_NEEDED` ELF ABI for each architecture
({need}`ARC_LIBC_0001`, {need}`SWR_LIBC_0040`).
```

```{comp} Ring 3 fsync and durable ext2 flush path
:id: COMP_LIBC_0040
:status: active
:posix: XSH/fsync (FSC)
:refines: ARC_LIBC_0001
:satisfies: SWR_LIBC_0077

`libc/src/vfs.c` gives the `fsync` cancellation point over `VFS_OP_FSYNC`, and
`libc/src/aio.c` runs `aio_fsync` on the AIO worker thread in FIFO order.
`servers/vfsserv/main.c` dispatches `VFS_OP_FSYNC` and persists ext2 mode and
ownership changes. `servers/vfsserv/ext2.c` commits the file inode, superblock,
group descriptor, and bitmaps and issues `BLK_OP_FLUSH` through `/dev/blk`
({need}`SWR_LIBC_0077`).
```

```{comp} Ring 3 wcwidth and wcswidth column width tables
:id: COMP_LIBC_0041
:status: active
:posix: XSH/wcwidth, XSH/wcswidth
:refines: ARC_LIBC_0001, ICD_LIBC_0012
:satisfies: SWR_LIBC_0078

`libc/src/wcwidth.c` gives `wcwidth` and `wcswidth` with sorted Unicode range
tables and binary search. The zero-width table covers combining marks, format
characters, and Hangul Jamo medial and trailing ranges. It includes Hangul Jamo
Extended-B, and keeps soft hyphen and prepended concatenation marks at width
`1`. The wide table covers exact East Asian Wide and Fullwidth ranges through
the CJK Extension planes. Both `wcwidth` and `iswprint` reject Unicode
noncharacters and line or paragraph separators. `libc/include/wchar.h` gates
both declarations under `_XOPEN_SOURCE` or default visibility
({need}`ICD_LIBC_0012`, {need}`SWR_LIBC_0078`).
```

```{comp} Standalone microkernel-dev Debian SDK packager and toolchain
:id: COMP_LIBC_0042
:status: active
:refines: ARC_LIBC_0001
:satisfies: SWR_LIBC_0079

`sdk/CMakeLists.txt` configures CPack `DEB` component packaging for
`microkernel-dev-<arch>_<ver>_all.deb` and optional
`microkernel-ports-dev-<arch>_<ver>_all.deb`. It installs clean `include/` and
`libc` headers, `crt0.o`, versioned `libc.a` and `libc.so` with symbolic link
chains, linker scripts, and `arm64` bare-metal builtins. It also installs
relocatable `MicrokernelToolchain.cmake` and `MicrokernelConfig.cmake`,
`microkernel-<arch>-cc`, `pkg-config` files, a standalone Ring 3 echo-server
example, and the user manual under `/usr/share/doc/microkernel-dev-<arch>/`
({need}`ARC_LIBC_0001`, {need}`SWR_LIBC_0079`).
```
