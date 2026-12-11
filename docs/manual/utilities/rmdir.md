# rmdir

Remove empty directories.

## Synopsis

```sh
rmdir [-p] dir...
```

## Description

`rmdir` removes each empty directory entry that a `dir` operand names. The
utility processes the operands in the order given on the command line. If a
command line names a directory and one of its subdirectories, the application
must specify the subdirectory before the parent directory. The asynchronous
events follow the default behavior. If a directory is non-empty or cannot be
removed, `rmdir` writes a diagnostic to `stderr` and gives a non-zero exit
status. It continues with the remaining `dir` operands.

## Options

| Option | Behavior |
| --- | --- |
| `-p` | Remove the operand and each empty parent pathname component |
| `--` | End option processing. Arguments after `--` count as operands |

With `-p`, `rmdir` applies `rmdir()` to the exact operand first and then removes
each newly empty parent component, which gives the behavior of `rmdir -p
$(dirname dir)`. Repeated and trailing slash characters do not cause errors. The
utility stops before the root directory. An unknown option or a missing operand
writes `rmdir: usage: rmdir [-p] dir...` to `stderr` and gives exit status `1`.
Repeated `-p` options and the `-pp` form act like one `-p` option.

## Operands

`dir` names one or more pathnames of empty directories to remove.

## Environment

`rmdir` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`, and
`LC_MESSAGES`. `rmdir` defines no message catalogs.

## Input and Output

`rmdir` reads no `stdin` data and writes no output files. It produces no
`stdout` output. The standard error carries diagnostic messages only.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | Every directory entry named by a `dir` operand was removed |
| `>0` | An error occurred |

## Examples

```sh
rmdir /tmp/empty
rmdir -p /tmp/a/b/c
rmdir -- -draft
```

## See Also

- [mkdir](mkdir.md)
- [rm](rm.md)
- [Utilities Reference](index.md)
