# uname

Display operating system and architecture information.

## Synopsis

```sh
uname [-a | -m | -n | -r | -s | -v]
```

## Description

`uname` queries `uname()` and prints system identification fields (`sysname`,
`nodename`, `release`, `version`, and `machine`).

## Options

| Option | Behavior |
| --- | --- |
| `-a` | Print all system information fields |
| `-m` | Print hardware architecture name |
| `-n` | Print network node hostname |
| `-r` | Print operating system release |
| `-s` | Print operating system name (default) |
| `-v` | Print operating system version |

## Operands

`uname` takes no operands.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes space-separated fields to `stdout`.

## Exit Status

`0` on success. Non-zero on invalid options.

## Examples

```sh
uname -a
uname -m
```

## See Also

- [getconf](getconf.md)
- [ps](ps.md)
- [Utilities Reference](index.md)
