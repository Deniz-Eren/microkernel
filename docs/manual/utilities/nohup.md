# nohup

Run a command immune to hangup signals.

## Synopsis

```sh
nohup [--] utility [argument...]
```

## Description

`nohup` ignores `SIGHUP`, redirects terminal `stdout` to `nohup.out` (or
`$HOME/nohup.out`), and executes `utility`.

## Options

| Option | Behavior |
| --- | --- |
| `--` | End option processing |

## Operands

`utility` and `argument` specify the command to run.

## Environment

`HOME` provides the fallback directory for `nohup.out` when the current
directory is not writable.

## Input and Output

Redirects terminal `stdout` to `nohup.out` and writes a notice to `stderr`.

## Exit Status

Returns the exit status of `utility`. Returns `126` or `127` on launch failure.

## Examples

```sh
nohup /boot/sh -c 'sleep 1; echo done'
```

## See Also

- [nice](nice.md)
- [timeout](timeout.md)
- [Utilities Reference](index.md)
