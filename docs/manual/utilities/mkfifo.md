# mkfifo

Create named pipe (FIFO) special files.

## Synopsis

```sh
mkfifo [-m mode] file...
```

## Description

`mkfifo` creates one or more FIFO special files backed by `pipeserv` and
`vfsserv`.

## Options

| Option | Behavior |
| --- | --- |
| `-m mode` | Set octal permission mode on created FIFOs |

## Operands

`file` lists one or more FIFO paths to create.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Produces no `stdout` output on success. Writes errors to `stderr`.

## Exit Status

`0` on success. Non-zero if creation fails.

## Examples

```sh
mkfifo /tmp/myfifo
```

## See Also

- [mkdir](mkdir.md)
- [rm](rm.md)
- [Utilities Reference](index.md)
