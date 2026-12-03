# time

Measure real, user, and system execution time of a command.

## Synopsis

```sh
time [--] utility [argument...]
```

## Description

`time` runs `utility`, waits for completion, and prints elapsed real, user, and
system CPU times using `clock_gettime()` and `times()`.

## Options

| Option | Behavior |
| --- | --- |
| `--` | End option processing |

## Operands

`utility` and `argument` specify the command to measure.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Passes standard streams to `utility` and writes timing lines (`real`, `user`,
`sys`) to `stderr`.

## Exit Status

Returns the exit status of `utility`. Returns `126` or `127` if `utility` fails
to start.

## Examples

```sh
time ls /boot
```

## See Also

- [timeout](timeout.md)
- [sleep](sleep.md)
- [Utilities Reference](index.md)
