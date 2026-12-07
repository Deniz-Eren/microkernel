# cut

Extract selected byte, character, or field ranges from lines.

## Synopsis

```sh
cut -b list [-n] [file...]
cut -c list [file...]
cut -f list [-d delim] [-s] [file...]
```

## Description

`cut` reads each input line and writes the selected byte, character, or field
ranges to `stdout`. The asynchronous events follow the default behavior.

## Options

| Option | Behavior |
| --- | --- |
| `-b list` | Select byte positions or ranges |
| `-c list` | Select character positions or ranges |
| `-d delim` | Set the single-character field delimiter for `-f` (default tab) |
| `-f list` | Select field numbers or ranges |
| `-n` | Apply to `-b` and do not split multi-byte characters |
| `-s` | Suppress lines without the field delimiter |
| `--` | End option processing |

## Operands

`file` lists input paths. `cut` reads `stdin` when it has no operands, and a `-`
operand selects `stdin`. A `list` item is `n`, `n-`, `-m`, or `n-m` with `n` and
`m` positive and `m` not less than `n`. Items join with commas or blanks.

## Environment

`cut` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`, and
`LC_MESSAGES`. `cut` defines no message catalogs.

## Input and Output

`cut` reads only the input files and `stdin`. It writes no output files.
`stdout` carries the selected slices. Field mode joins selected fields with the
delimiter and writes one newline per line. A line without a delimiter passes
through whole unless `-s` is set. `stderr` carries usage diagnostics for bad
options and the `perror()` diagnostic for files that cannot be opened or read.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | All input was processed successfully |
| `1` | An option, operand, input, or `stdout` error occurred |

## Examples

```sh
cut -d: -f1,3 /tmp/table.txt
cut -c1-8 /tmp/log.txt
```

The first example prints the first and third colon-separated fields of each
line. The second example prints the first eight characters of each line.

## See Also

- [paste](paste.md)
- [awk](awk.md)
- [Utilities Reference](index.md)
