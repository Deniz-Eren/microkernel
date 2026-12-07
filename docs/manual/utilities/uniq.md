# uniq

Report or filter adjacent duplicate lines.

## Synopsis

```sh
uniq [-c|-d|-u] [-f fields] [-i] [-s char] [input_file [output_file]]
```

## Description

`uniq` reads one input file and compares adjacent lines. It writes one copy of
each input line, and it drops the second and later copies of a repeated adjacent
line. The trailing `<newline>` of each input line takes no part in a comparison.
Lines that are not adjacent never count as repeats.

The comparison uses the key that remains after `-f fields` and `-s char` skip
part of the line. The utility compares keys with `strcoll()` in the current
collating locale. The `-i` option folds letter case during the comparison. The
asynchronous events follow the default behavior.

## Options

| Option | Behavior |
| --- | --- |
| `-c` | Precede each output line with its occurrence count |
| `-d` | Write repeated lines only |
| `-f fields` | Skip the first `fields` fields during comparison |
| `-i` | Ignore letter case during comparison |
| `-s char` | Skip the first `char` characters during comparison |
| `-u` | Write non-repeated lines only |
| `--` | End option processing |

A field is zero or more `<blank>` characters followed by zero or more
non-`<blank>` characters. The `-s char` skip counts characters through
`mbrtowc()`, so one multibyte character counts as one character. The `-f` and
`-s` option-arguments must be non-negative decimal integers. A bad argument
gives the usage diagnostic. The `-d` and `-u` options together suppress every
output line.

## Operands

`input_file` names the input file. The default is `stdin`. A `-` operand also
selects `stdin`. `output_file` names the output file, and the default is
`stdout`. A `-` output operand also selects `stdout`. The utility creates or
truncates the output file.

## Environment

`uniq` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_COLLATE`,
`LC_CTYPE`, and `LC_MESSAGES`. `LC_COLLATE` selects the collating sequence for
the key comparison, and `LC_CTYPE` selects the multibyte decoding for `-s char`.

## Input and Output

`uniq` reads text lines from `input_file` and writes the filtered lines to
`output_file`. With `-c`, each output line has the form `%lu %s`, where the
number gives the occurrence count. Without `-c`, each output line has the form
`%s`. The `stderr` stream carries the usage diagnostic and the `perror()` and
stream error diagnostics.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | `uniq` filtered the input successfully |
| `1` | An option, operand, file, or stream error occurred |

A missing input file, a directory operand, an unwritable output path, a read
error, a write error, and a close error each give a diagnostic. Each of these
cases gives exit status `1`.

## Examples

```sh
sort names.txt | uniq -c
uniq -d -f 1 data.txt summary.txt
```

The first example counts adjacent duplicate lines in sorted input. The second
example writes only repeated lines, with the first field skipped, into
`summary.txt`.

## See Also

- [sort](sort.md)
- [comm](comm.md)
- [Utilities Reference](index.md)
