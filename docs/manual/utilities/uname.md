# uname

Display operating system and architecture information.

## Synopsis

```sh
uname [-amnrsv]
```

## Description

`uname` queries `uname()` and prints the selected system identification fields
(`sysname`, `nodename`, `release`, `version`, and `machine`). Each selected
field prints in the fixed order `sysname`, `nodename`, `release`, `version`, and
`machine`. Single spaces separate the fields, and one newline ends the line.

Without options, `uname` prints the `sysname` field like `-s`. The `-a` option
prints all fields like `-mnrsv`. Options can group and repeat, and the print
order stays fixed. The asynchronous events follow the default behavior.

## Options

| Option | Behavior |
| --- | --- |
| `-a` | Print all fields like `-mnrsv` |
| `-m` | Print the hardware architecture name |
| `-n` | Print the network node hostname |
| `-r` | Print the operating system release |
| `-s` | Print the operating system name (default) |
| `-v` | Print the operating system version |
| `--` | End option processing |

An invalid option or any operand writes a usage diagnostic to `stderr` and gives
exit status `1`. A `uname()` or `stdout` write error also gives exit status `1`.

## Operands

`uname` takes no operands.

## Environment

`uname` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`, and
`LC_MESSAGES`. `uname` defines no message catalogs.

## Input and Output

`uname` reads no `stdin` and writes no files. It writes the space-separated
selected fields to `stdout` and the diagnostics to `stderr`.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | The fields printed successfully |
| `1` | An option, operand, `uname()`, or `stdout` error occurred |

## Examples

```sh
uname
uname -a
uname -mr
```

The first example prints the operating system name. The second example prints
all system information fields. The third example prints the release and the
hardware architecture name in that order.

## See Also

- [getconf](getconf.md)
- [ps](ps.md)
- [Utilities Reference](index.md)
