# timeout

Run a command with an upper time limit.

## Synopsis

```sh
timeout [-f] [-p] [-k duration] [-s signal] [--] duration utility [argument...]
```

## Description

`timeout` executes `utility` and sends a termination signal if it stays alive
past `duration`.

## Options

- `-f`: Run `utility` in the foreground process group.
- `-k duration`: Send `SIGKILL` if still running `duration` after the initial
  signal.
- `-p`: Preserve the timed-out command exit status.
- `-s signal`: Specify signal name or number (default `SIGTERM`).
- `--`: End option processing.

## Operands

`duration` gives the timeout (supporting `s`, `m`, `h`, `d` suffixes). `utility`
and `argument` name the command.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Passes standard streams to `utility` and writes errors to `stderr`.

## Exit Status

Returns `utility` exit status if it completes in time, or `124` on timeout.

## Examples

```sh
timeout 2 sleep 10
timeout -s KILL 1 /boot/sh -c 'sleep 5'
```

## See Also

- [sleep](sleep.md)
- [time](time.md)
- [Utilities Reference](index.md)
