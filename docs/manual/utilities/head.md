# head

Output the first part of files.

## Synopsis

```sh
head [-n count] [file...]
```

## Description

`head` copies the first `count` lines (default `10`) of each input file or
`stdin` to `stdout`.

## Options

| Option | Behavior |
| --- | --- |
| `-n count` | Output the first `count` lines of each file |

## Operands

`file` lists input files (defaults to `stdin`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes leading lines to `stdout`, printing `==> file <==` headers when multiple
files are given.

## Exit Status

`0` on success. Non-zero on invalid count or I/O errors.

## Examples

```sh
head -n 5 /etc/ld.so.conf
```

## See Also

- [tail](tail.md)
- [cat](cat.md)
- [Utilities Reference](index.md)
