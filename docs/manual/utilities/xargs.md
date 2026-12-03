# xargs

Build and execute command lines from standard input.

## Synopsis

```sh
xargs [-0] [-r] [-t] [-x] [-E eofstr] [-I replstr] [-L num] \
  [-n maxargs] [-s size] [--] [utility [argument...]]
```

## Description

`xargs` reads delimited items from `stdin` and invokes `utility` (default
`echo`) one or more times with batched arguments.

## Options

| Option | Behavior |
| --- | --- |
| `-0` | Use NUL bytes as input delimiters |
| `-E eofstr` | Stop reading input at `eofstr` |
| `-I replstr` | Replace occurrences of `replstr` per input line |
| `-L num` | Use at most `num` non-blank input lines per command |
| `-n maxargs` | Use at most `maxargs` arguments per command |
| `-r` | Do not run `utility` if input is empty |
| `-s size` | Limit each command line to `size` bytes |
| `-t` | Print each command line to `stderr` before executing |
| `-x` | Exit if `-s` size limit is exceeded |
| `--` | End option processing |

## Operands

`utility` and `argument` specify the command template (defaults to `echo`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Reads argument tokens from `stdin` and runs child commands inheriting `stdout`
and `stderr`.

## Exit Status

`0` if all invocations succeed. Non-zero on child failure or execution errors.

## Examples

```sh
find /tmp -type f | xargs -r ls -l
```

## See Also

- [find](find.md)
- [sh](sh.md)
- [Utilities Reference](index.md)
