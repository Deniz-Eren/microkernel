# tee

Copy standard input to standard output and files.

## Synopsis

```sh
tee [-a] [-i] [file...]
```

## Description

`tee` reads from `stdin` and writes every byte simultaneously to `stdout` and to
each named output file.

## Options

| Option | Behavior |
| --- | --- |
| `-a` | Append to output files instead of overwriting them |
| `-i` | Ignore `SIGINT` signals |

## Operands

`file` lists zero or more output file paths.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Copies `stdin` to `stdout` and all output files.

## Exit Status

`0` on success. Non-zero if any output file fails to open or write.

## Examples

```sh
echo hello | tee -a /tmp/log.txt
```

## See Also

- [cat](cat.md)
- [sh](sh.md)
- [Utilities Reference](index.md)
