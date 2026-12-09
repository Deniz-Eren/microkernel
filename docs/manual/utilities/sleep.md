# sleep

Suspend execution for a specified duration.

## Synopsis

```sh
sleep [--] time
```

## Description

`sleep` suspends the calling process for `time` whole seconds via `nanosleep()`.
A `time` value of `0` returns immediately without blocking. Any other signal
keeps its inherited disposition.

`sleep` installs a `SIGALRM` handler unless the inherited `SIGALRM` disposition
is `SIG_IGN`. A delivered `SIGALRM` interrupts the sleep and ends `sleep` with
exit status `0`. Signals like `SIGINT` and `SIGTERM` keep their default
dispositions and terminate `sleep` immediately.

## Options

| Option | Behavior |
| --- | --- |
| `--` | End option processing |

An unknown option writes a usage diagnostic to `stderr` and gives exit status
`1`.

## Operands

`time` gives the whole seconds as a non-negative decimal integer. The value must
use ASCII digits only. Signs, whitespace, fractions, suffixes, empty strings,
and values that exceed `LONG_MAX` are invalid.

Zero operands and more than one operand write a usage diagnostic to `stderr` and
give exit status `1`.

## Environment

`sleep` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`, and
`LC_MESSAGES`. `sleep` defines no message catalogs.

## Input and Output

`sleep` reads no `stdin` and writes no files. It writes no output on success. It
writes invalid-time and usage diagnostics to `stderr`.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | The interval elapsed or `SIGALRM` ended the sleep |
| `1` | An option, operand, invalid `time`, or `nanosleep()` error occurred |

## Examples

```sh
sleep 1
sleep 300
sleep -- 0
```

The first example suspends the process for one second. The second example
suspends it for five minutes. The third example returns immediately.

## See Also

- [timeout](timeout.md)
- [time](time.md)
- [Utilities Reference](index.md)
