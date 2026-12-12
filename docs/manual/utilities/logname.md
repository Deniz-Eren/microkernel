# logname

Print the current user login name.

## Synopsis

```sh
logname
```

## Description

`logname` writes the user's login name to `stdout`. The login name is the string
that `getlogin()` returns for the calling session. The utility ignores the
`LOGNAME` environment variable so shell edits to `LOGNAME` do not alter the
reported login name. The asynchronous events follow the default behavior.

## Options

| Option | Behavior |
| --- | --- |
| `--` | End option processing. Arguments after `--` count as operands |

`logname` accepts no other options. An unknown option or an operand writes the
usage message `logname: usage: logname` to `stderr`. The utility gives exit
status `1` for these errors.

## Operands

`logname` takes no operands.

## Environment

`logname` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`,
and `LC_MESSAGES`. `logname` defines no message catalogs.

## Input and Output

`logname` reads no `stdin` data and writes no output files. It writes a single
line with the login name and a newline to `stdout`. The standard error carries
diagnostic messages only.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | The login name printed successfully |
| `>0` | An error occurred |

## Examples

```sh
logname
logname --
```

## See Also

- [id](id.md)
- [tty](tty.md)
- [Utilities Reference](index.md)
