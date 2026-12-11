# mkfifo

Create named pipe (FIFO) special files.

## Synopsis

```sh
mkfifo [-m mode] file...
```

## Description

`mkfifo` creates each FIFO special file that a `file` operand names. The utility
processes the operands in the order given on the command line. Without `-m`,
`mkfifo` creates each FIFO with mode `0666` masked by the process file mode
creation mask (`umask`). If a FIFO cannot be created, `mkfifo` writes a
diagnostic to `stderr` and gives a non-zero exit status. It continues with the
remaining `file` operands. The asynchronous events follow the default behavior.

## Options

| Option | Behavior |
| --- | --- |
| `-m mode` | Set the permission bits of each new FIFO to `mode` |
| `--` | End option processing. Arguments after `--` count as operands |

The `-m` option-argument takes the same form as the `chmod` mode operand. It is
either a non-negative octal integer or a symbolic mode string. In the symbolic
form, the `+` and `-` operators work relative to an assumed initial mode of
`a=rw`. An omitted `who` applies the process `umask`. A repeated `-m` option
gives the last mode on the command line.

`mkfifo` applies the exact mode without `umask` stripping bits from it. A
following `chmod()` sets the `S_ISUID`, `S_ISGID`, or `S_ISVTX` bits when the
mode names them. An unknown option, a missing `-m` argument, or a missing
operand writes the usage message `mkfifo: usage: mkfifo [-m mode] file...` to
`stderr`. The utility gives exit status `1` for these errors.

## Operands

`file` names one or more pathnames of FIFO special files to create.

## Environment

`mkfifo` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`,
and `LC_MESSAGES`. `mkfifo` defines no message catalogs.

## Input and Output

`mkfifo` reads no `stdin` data and writes no output files. It produces no
`stdout` output. The standard error carries diagnostic messages only.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | Every FIFO was created |
| `>0` | An error occurred |

## Examples

```sh
mkfifo /tmp/myfifo
mkfifo -m 0600 /tmp/private_pipe
mkfifo -m u=rw,go=r /tmp/shared_pipe
mkfifo -- -draft
```

## See Also

- [chmod](chmod.md)
- [rm](rm.md)
- [Utilities Reference](index.md)
