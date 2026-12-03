# tail

Output the last part of files.

## Synopsis

```sh
tail [-f] [-n count | -c bytes] [file...]
```

## Description

`tail` prints the trailing lines (default `10`) or bytes of each input file or
`stdin`.

## Options

| Option | Behavior |
| --- | --- |
| `-c bytes` | Output the last `bytes` bytes (or start at `+N`) |
| `-f` | Continue following appended data on the file |
| `-n count` | Output the last `count` lines (or start at `+N`) |

## Operands

`file` lists input files (defaults to `stdin`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes trailing lines or bytes to `stdout` and errors to `stderr`.

## Exit Status

`0` on success. Non-zero on invalid counts or file errors.

## Examples

```sh
tail -n 20 /tmp/output.log
```

## See Also

- [head](head.md)
- [cat](cat.md)
- [Utilities Reference](index.md)
