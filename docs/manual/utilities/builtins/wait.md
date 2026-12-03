# wait

Shell regular built-in command. Wait for background child processes to complete.

## Synopsis

```sh
wait [--] [pid...]
```

## Description

`wait` blocks until the specified background PIDs (or all active background jobs
when omitted) exit and returns the exit status.

## Options

| Option | Behavior |
| --- | --- |
| `--` | End option processing |

## Operands

`pid` lists optional child process IDs.

## Environment

Uses no custom environment variables.

## Input and Output

Produces no output.

## Exit Status

Returns the exit status of the last waited PID (or `0` when waiting for all
children).

## Examples

```sh
sleep 1 &
wait
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
