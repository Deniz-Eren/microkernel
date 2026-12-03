# sleep

Suspend execution for a specified duration.

## Synopsis

```sh
sleep [--] seconds
```

## Description

`sleep` pauses the calling process for `seconds` (supporting integer or
fractional durations) via `clock_nanosleep()`.

## Options

| Option | Behavior |
| --- | --- |
| `--` | End option processing |

## Operands

`seconds` is a non-negative duration in seconds.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Produces no output on success. Writes invalid-duration errors to `stderr`.

## Exit Status

`0` when the interval elapses. Non-zero on invalid operands.

## Examples

```sh
sleep 1
sleep 0.2
```

## See Also

- [timeout](timeout.md)
- [time](time.md)
- [Utilities Reference](index.md)
