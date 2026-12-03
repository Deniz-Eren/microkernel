# cat

Concatenate and print files to standard output.

## Synopsis

```sh
cat [file...]
```

## Description

`cat` reads each file in sequence and copies its bytes unchanged to `stdout`.
With no operands or with `-`, `cat` reads from `stdin`.

## Options

Accepts no command-line options in the current build.

## Operands

`file` lists input paths (use `-` for `stdin`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Copies raw bytes from inputs to `stdout`. Writes open or read failures to
`stderr`.

## Exit Status

`0` when all inputs copy cleanly. Non-zero if any file fails to open or read.

## Examples

```sh
cat /etc/ld.so.conf
cat /tmp/a.txt /tmp/b.txt
```

## See Also

- [head](head.md)
- [tail](tail.md)
- [Utilities Reference](index.md)
