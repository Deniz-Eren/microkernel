# wc

Count lines, words, and bytes in files.

## Synopsis

```sh
wc [-c|-m] [-l] [-w] [file...]
```

## Description

`wc` reports line, word, and byte or character counts for each input and for
`stdin`. A line ends with a newline character. A word is a non-empty string that
white space separates. The asynchronous events follow the default behavior. When
the command has no option, `wc` prints all three counts. Each option selects one
count.

## Options

| Option | Behavior |
| --- | --- |
| `-c` | Print byte counts |
| `-m` | Print character counts under the current locale |
| `-l` | Print line counts |
| `-w` | Print word counts |
| `--` | End option processing |

The `-c` and `-m` options exclude each other.

## Operands

`file` lists input paths. `wc` reads `stdin` when it has no operands, and a `-`
operand selects `stdin`. The utility prints a `total` row when it has more than
one operand.

## Environment

`wc` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`, and
`LC_MESSAGES`. The `-m` option decodes characters with `LC_CTYPE`. `wc` defines
no message catalogs.

## Input and Output

`wc` reads only the input files and `stdin`. It writes no output files. `stdout`
carries the counts, and `stderr` carries the usage diagnostic for bad options
and the `perror()` diagnostic for files that cannot be opened or read. The
utility continues with the next input after a file error.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | All input was processed successfully |
| `1` | An option, input, or `stdout` error occurred |

## Examples

```sh
wc -l /tmp/a.txt
wc /tmp/a.txt /tmp/b.txt
```

The first example prints only line counts. The second example prints all three
counts for each file and the `total` row.

## See Also

- [cksum](cksum.md)
- [cat](cat.md)
- [Utilities Reference](index.md)
