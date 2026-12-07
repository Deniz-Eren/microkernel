# head

Copy the first part of files.

## Synopsis

```sh
head [-c number|-n number] [file...]
```

## Description

`head` copies the first `number` lines or bytes of each input file or `stdin` to
`stdout`. The default count is 10 lines. The asynchronous events follow the
default behavior.

## Options

| Option | Behavior |
| --- | --- |
| `-c number` | Copy the first `number` bytes of each file |
| `-n number` | Copy the first `number` lines of each file (the default) |
| `--` | End option processing |

## Operands

`file` lists input paths. `head` reads `stdin` when it has no operands, and a
`-` operand selects `stdin`. Each `number` option-argument must be a positive
decimal integer. When a file holds less than `number` lines or bytes, `head`
copies it in full without an error.

## Environment

`head` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`, and
`LC_MESSAGES`. `head` defines no message catalogs.

## Input and Output

`head` reads only the input files and `stdin`. It writes no output files.
`stdout` carries the designated portions of each input. With multiple file
operands, the output of each file starts with the `"\n==> %s <==\n"` header,
except that the first header omits the leading newline. `stderr` carries the
usage diagnostic for bad options and the `perror()` diagnostic for files that
cannot be opened or read.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | All input was processed successfully |
| `1` | An option, operand, input, or `stdout` error occurred |

## Examples

```sh
head -n 5 /tmp/code.c
```

The example copies the first five lines of one file.

## See Also

- [tail](tail.md)
- [Utilities Reference](index.md)
