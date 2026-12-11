# mkdir

Create directories.

## Synopsis

```sh
mkdir [-p] [-m mode] dir...
```

## Description

`mkdir` creates each directory that a `dir` operand names. The utility processes
the operands in the order given on the command line. Without `-m`, `mkdir`
creates each directory with mode `0777` masked by the process file mode creation
mask (`umask`). If a directory cannot be created, `mkdir` writes a diagnostic to
`stderr` and gives a non-zero exit status. It continues with the remaining `dir`
operands. The asynchronous events follow the default behavior.

## Options

| Option | Behavior |
| --- | --- |
| `-m mode` | Set the permission bits of each new directory to `mode` |
| `-p` | Create missing parent directories and ignore existing directories |
| `--` | End option processing. Arguments after `--` count as operands |

The `-m` option-argument takes the same form as the `chmod` mode operand. It is
either a non-negative octal integer or a symbolic mode string. In the symbolic
form, the `+` and `-` operators work relative to an assumed initial mode of
`a=rwx`. An omitted `who` applies the process `umask`. A repeated `-m` option
gives the last mode on the command line.

`mkdir` applies the exact mode without `umask` stripping bits from it. A
following `chmod()` sets the `S_ISUID`, `S_ISGID`, or `S_ISVTX` bits when the
mode names them.

With `-p`, `mkdir` creates each missing intermediate pathname component with the
default mode modified by `u+wx`, so that `-p` works under a restrictive `umask`.
The `-m` mode applies only to the final directory. The `-p` option makes `mkdir`
ignore each `dir` operand that names an existing directory without error and
without changing its permissions. An unknown option or a missing operand writes
`mkdir: usage: mkdir [-p] [-m mode] dir...` to `stderr` and gives exit status
`1`.

## Operands

`dir` names one or more pathnames of directories to create.

## Environment

`mkdir` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`, and
`LC_MESSAGES`. `mkdir` defines no message catalogs.

## Input and Output

`mkdir` reads no `stdin` data and writes no output files. It produces no
`stdout` output. The standard error carries diagnostic messages only.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | Every directory was created, or `-p` ignored existing operands |
| `>0` | An error occurred |

## Examples

```sh
mkdir /tmp/newdir
mkdir -p /tmp/a/b/c
mkdir -m 0700 /tmp/private
mkdir -m u=rwx,go=rx /tmp/shared
mkdir -- -draft
```

## See Also

- [chmod](chmod.md)
- [rmdir](rmdir.md)
- [rm](rm.md)
- [Utilities Reference](index.md)
