# split

Split a file into pieces.

## Synopsis

```sh
split [-a suffix_length] [-l line_count | -b n[k|m]] [file [name]]
```

## Description

`split` reads an input file and writes zero or more output files. Each output
file gets a unique suffix of lowercase letters in a base-26 digit system. The
default size of each output file is `1000` lines. The `-b` or `-l` option sets
the output size.

By default, `split` names the output files `x` followed by a two-character
suffix that starts with `aa`. An empty input creates no output file and is not
an error. The asynchronous events follow the default behavior.

## Options

| Option | Behavior |
| --- | --- |
| `-a suffix_length` | Use `suffix_length` letters per suffix, default two |
| `-b n[k\|m]` | Split into pieces of `n` bytes, or with `k` or `m` scaled |
| `-l line_count` | Split into pieces of `line_count` lines, default 1000 |
| `--` | End option processing |

The `k` multiplier scales by 1024 and the `m` multiplier scales by 1048576. The
`-b` and `-l` options exclude each other. The option-arguments are positive
decimal integers. If the input needs more files than the suffix length allows,
`split` writes a diagnostic and exits with status `1`. It keeps the files with
valid suffixes.

## Operands

`file` is the input path. `split` reads `stdin` when it has no operand, and a
`-` operand selects `stdin`. `name` sets the output file name prefix and
defaults to `x`. The prefix basename plus the suffix length must not exceed
`NAME_MAX` bytes.

## Environment

`split` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`, and
`LC_MESSAGES`. `split` defines no message catalogs.

## Input and Output

`split` reads only the input file or `stdin`. A final line without a newline
stays in the last output file. In `-b` mode, `split` copies binary bytes without
change. `stdout` stays unused. `stderr` carries the usage diagnostic for bad
options and the `perror()` diagnostic for input and output errors.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | All input was processed successfully |
| `1` | An option, operand, name, suffix, or I/O error occurred |

## Examples

```sh
split -l 2 /tmp/a.txt chunk
split -b 1k /tmp/big.bin part
```

The first example splits `/tmp/a.txt` into two-line files with the `chunk`
prefix. The second example splits `/tmp/big.bin` into 1024-byte files.

## See Also

- [csplit](csplit.md)
- [cat](cat.md)
- [Utilities Reference](index.md)
