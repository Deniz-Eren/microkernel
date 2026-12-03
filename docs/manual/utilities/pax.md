# pax

Read, write, and copy portable archives (ustar and cpio).

## Synopsis

```sh
pax [-v] [-f archive] [pattern...]
pax -r [-k] [-u] [-v] [-f archive] [-s repl]... [pattern...]
pax -w [-a] [-v] [-x format] [-b size] [-f archive] [file...]
pax -r -w [-l] [-v] [file...] directory
```

## Description

`pax` lists, extracts (`-r`), creates (`-w`), and copies (`-r -w`) POSIX `ustar`
and `cpio` archives.

## Options

| Option | Behavior |
| --- | --- |
| `-a` | Append files to an existing archive |
| `-b size` | Set archive block size |
| `-c` | Invert pattern matching |
| `-d` | Do not descend into matched directories |
| `-f archive` | Specify archive pathname |
| `-H / -L` | Control symbolic link traversal |
| `-i` | Prompt interactively for file renaming |
| `-k` | Do not overwrite existing files |
| `-l` | Link files instead of copying in `-r -w` mode |
| `-n` | Select only the first archive member matching each pattern |
| `-p spec` | Preserve specified file attributes |
| `-r` | Read (extract) archive members |
| `-s repl` | Modify member names with `/old/new/` substitution |
| `-u` | Overwrite only when source is newer |
| `-v` | Print verbose listing |
| `-w` | Write files to an archive |
| `-x format` | Select archive format (`ustar` or `cpio`) |
| `-X` | Do not cross filesystem boundaries |

## Operands

`pattern` filters members when reading. `file` lists files to archive when
writing.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Reads or writes archives via `-f archive` or `stdin`/`stdout`. Writes listings
to `stdout`.

## Exit Status

`0` on success. Non-zero on archive or I/O errors.

## Examples

```sh
pax -w -f /tmp/out.tar /tmp/dir
pax -r -v -f /tmp/out.tar
```

## See Also

- [tar](tar.md)
- [cp](cp.md)
- [Utilities Reference](index.md)
