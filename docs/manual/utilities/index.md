# Utilities Reference

This section documents the current as-is behavior of all shipped Ring 3
command-line utilities and shell built-in commands in `microkernel`. Utilities
target interfaces from POSIX.1-2024 (IEEE Std 1003.1-2024), and each command
page expands as utility hardening tasks complete.

```{note}
POSIX® is a registered trademark of the Institute of Electrical and Electronic
Engineers, Inc. Command pages use original descriptions and make no claim of
official certification.
```

## Standard Conventions

- **Exit status:** `0` indicates success. Non-zero values indicate an error or
  specific command condition.
- **Options:** Commands follow standard single-letter option parsing (`getopt`)
  and accept `--` to end option processing.
- **Output streams:** Normal output writes to `stdout` (fd `1`). Diagnostics
  write to `stderr` (fd `2`).

## Available Command Pages

- [Shell Built-In Commands](builtins/index.md): Special and regular built-in
  commands executed directly inside `sh`.
- [at](at.md): Schedule deferred command execution.
- [awk](awk.md): Pattern scanning and text processing language.
- [basename](basename.md): Return the non-directory portion of a pathname.
- [batch](batch.md): Queue commands for execution when system load permits.
- [bc](bc.md): Arbitrary-precision arithmetic calculator.
- [cat](cat.md): Concatenate and print files to standard output with `-u`.
- [chgrp](chgrp.md): Change the group ownership of files.
- [chmod](chmod.md): Change file mode permission bits.
- [chown](chown.md): Change file owner and optional group.
- [cksum](cksum.md): Calculate CRC-32 checksums and byte counts.
- [cmp](cmp.md): Compare two files byte by byte.
- [comm](comm.md): Compare two sorted files line by line.
- [cp](cp.md): Copy files and directories.
- [crontab](crontab.md): Manage per-user scheduled job tables.
- [csplit](csplit.md): Split a file into sections determined by context.
- [cut](cut.md): Extract selected byte, character, or field ranges from lines.
- [dd](dd.md): Convert and copy a file using block-oriented operands.
- [df](df.md): Report total, used, and available space on mounted filesystems.
- [diff](diff.md): Compare files or directories and show line differences.
- [dirname](dirname.md): Return the directory portion of a pathname.
- [du](du.md): Estimate file and directory space usage.
- [echo](echo.md): Write arguments to standard output.
- [ed](ed.md): Interactive and scriptable line-oriented text editor.
- [env](env.md): Set the environment for command invocation.
- [expand](expand.md): Convert tab characters into spaces.
- [expr](expr.md): Evaluate arithmetic, comparison, and regex expressions.
- [false](false.md): Return a non-zero exit status.
- [file](file.md): Classify file types by metadata and content signatures.
- [find](find.md): Search directory hierarchies using predicate expressions.
- [fold](fold.md): Wrap input lines to a specified width.
- [gencat](gencat.md): Generate a formatted message catalog from text sources.
- [getconf](getconf.md): Query system and path configuration values.
- [getent](getent.md): Look up entries from libc NSS databases.
- [gettext](gettext.md): Look up a localized message string from a catalog.
- [grep](grep.md): Search files for lines matching a pattern.
- [head](head.md): Copy the first part of files.
- [iconv](iconv.md): Convert text between character encodings.
- [id](id.md): Display user and group identity information.
- [join](join.md): Join lines of two sorted files on a common field.
- [ldconfig](ldconfig.md): Update shared library DT_SONAME symbolic links.
- [ldd](ldd.md): Print shared library dependencies of a dynamic ELF binary.
- [ln](ln.md): Create hard links or symbolic links between files.
- [locale](locale.md): Display current locale settings and categories.
- [localedef](localedef.md): Compile locale definition files.
- [logger](logger.md): Write messages to the system log.
- [logname](logname.md): Print the current user login name.
- [lp](lp.md): Submit files to the print spool queue.
- [ls](ls.md): List directory contents.
- [m4](m4.md): General-purpose macro processor.
- [mailx](mailx.md): Send and read local mail messages.
- [mesg](mesg.md): Permit or deny write messages to the current terminal.
- [mkdir](mkdir.md): Create directories.
- [mkfifo](mkfifo.md): Create named pipe (FIFO) special files.
- [msgfmt](msgfmt.md): Compile portable object (.po) files into binary (.mo)
  catalogs.
- [mv](mv.md): Move or rename files and directories.
- [nc](nc.md): TCP and UDP network client and listener utility.
- [newgrp](newgrp.md): Switch the active group identity and start a shell.
- [ngettext](ngettext.md): Look up a plural-form localized message string.
- [nice](nice.md): Run a utility with a modified scheduling priority.
- [nohup](nohup.md): Run a command immune to hangup signals.
- [paste](paste.md): Merge corresponding lines of files.
- [patch](patch.md): Apply a diff file to an original file.
- [pathchk](pathchk.md): Check pathname validity and portability.
- [pax](pax.md): Read, write, and copy portable archives (ustar and cpio).
- [ping](ping.md): Send ICMP echo requests over `/dev/net`.
- [pr](pr.md): Format text files for paginated printing.
- [printf](printf.md): Format and print arguments.
- [ps](ps.md): Report active process status.
- [readlink](readlink.md): Display the target of a symbolic link.
- [realpath](realpath.md): Resolve a pathname to its canonical absolute path.
- [renice](renice.md): Adjust nice priorities of running processes.
- [rm](rm.md): Remove files and directories.
- [rmdir](rmdir.md): Remove empty directories.
- [sed](sed.md): Stream editor for filtering and transforming text.
- [sh](sh.md): POSIX-targeted Ring 3 command language interpreter.
- [sleep](sleep.md): Suspend execution for a specified duration.
- [sort](sort.md): Sort, merge, or verify order of text lines.
- [split](split.md): Split a file into fixed-size pieces.
- [ssh-keygen](ssh-keygen.md): Generate and manage OpenSSH authentication keys.
- [sshd](sshd.md): OpenSSH secure shell daemon.
- [sshd-setup](sshd-setup.md): Initialize OpenSSH host keys and launch `sshd`.
- [strings](strings.md): Find printable character strings in binary files.
- [stty](stty.md): Display or change terminal line discipline settings.
- [tabs](tabs.md): Set terminal hardware tab stops.
- [tail](tail.md): Output the last part of files.
- [tar](tar.md): Create, list, and extract archive files (`bsdtar`).
- [tee](tee.md): Copy standard input to standard output and files.
- [test](test.md): Evaluate conditional file, string, and integer expressions.
- [time](time.md): Measure real, user, and system execution time of a command.
- [timeout](timeout.md): Run a command with an upper time limit.
- [touch](touch.md): Create empty files or update file timestamps.
- [tput](tput.md): Emit terminal control sequences for named capabilities.
- [tr](tr.md): Translate, squeeze, or delete characters from standard input.
- [true](true.md): Return a zero exit status.
- [tsort](tsort.md): Perform a topological sort on directed pairs.
- [tty](tty.md): Print the pathname of the terminal connected to standard input.
- [tzselect](tzselect.md): Interactively select a timezone identifier.
- [uname](uname.md): Display operating system and architecture information.
- [unexpand](unexpand.md): Convert spaces into tab characters.
- [uniq](uniq.md): Report or filter adjacent duplicate lines.
- [uudecode](uudecode.md): Decode a file encoded by `uuencode`.
- [uuencode](uuencode.md): Encode a binary file into printable ASCII text.
- [wc](wc.md): Count lines, words, and bytes in files.
- [write](write.md): Send a message to another user terminal.
- [xargs](xargs.md): Build and execute command lines from standard input.
- [zdump](zdump.md): Display current time or transition dates for timezones.
- [zic](zic.md): Compile timezone description files into binary zoneinfo data.

```{toctree}
:maxdepth: 1
:titlesonly:
:hidden:

builtins/index
at
awk
basename
batch
bc
cat
chgrp
chmod
chown
cksum
cmp
comm
cp
crontab
csplit
cut
dd
df
diff
dirname
du
echo
ed
env
expand
expr
false
file
find
fold
gencat
getconf
getent
gettext
grep
head
iconv
id
join
ldconfig
ldd
ln
locale
localedef
logger
logname
lp
ls
m4
mailx
mesg
mkdir
mkfifo
msgfmt
mv
nc
newgrp
ngettext
nice
nohup
paste
patch
pathchk
pax
ping
pr
printf
ps
readlink
realpath
renice
rm
rmdir
sed
sh
sleep
sort
split
ssh-keygen
sshd
sshd-setup
strings
stty
tabs
tail
tar
tee
test
time
timeout
touch
tput
tr
true
tsort
tty
tzselect
uname
unexpand
uniq
uudecode
uuencode
wc
write
xargs
zdump
zic
```
