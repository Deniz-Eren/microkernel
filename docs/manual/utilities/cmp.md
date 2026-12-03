# cmp

Compare two files byte by byte.

## Synopsis

```sh
cmp [-l | -s] file1 file2
```

## Description

`cmp` compares `file1` and `file2` byte by byte and reports the first differing
byte offset and line number.

## Options

- `-l`: Print the byte number and differing octal byte values for every
  mismatch.
- `-s`: Suppress all output and return exit status only.

## Operands

`file1` and `file2` specify the two paths to compare (use `-` for `stdin`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes mismatch locations to `stdout` unless `-s` is set. Writes errors to
`stderr`.

## Exit Status

`0` if files are identical. `1` if files differ. `>1` on errors.

## Examples

```sh
cmp /tmp/a.bin /tmp/b.bin
cmp -s /tmp/a.txt /tmp/b.txt
```

## See Also

- [diff](diff.md)
- [comm](comm.md)
- [Utilities Reference](index.md)
