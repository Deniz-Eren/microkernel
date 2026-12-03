# batch

Queue commands for execution when system load permits.

## Synopsis

```sh
batch [--]
```

## Description

`batch` reads shell commands from `stdin` and queues them for deferred execution
using the `at` batch queue.

## Options

| Option | Behavior |
| --- | --- |
| `--` | End option processing |

## Operands

`batch` takes no file operands.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Reads commands from `stdin` and prints job confirmation to `stdout`.

## Exit Status

`0` on success. Non-zero on queue or I/O errors.

## Examples

```sh
echo 'ls /tmp' | batch
```

## See Also

- [at](at.md)
- [crontab](crontab.md)
- [Utilities Reference](index.md)
