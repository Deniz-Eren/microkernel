# tee

Duplicate standard input.

## Synopsis

```sh
tee [-ai] [file...]
```

## Description

`tee` copies standard input to `stdout` and makes a copy in each output file.
The utility does not buffer its output. Every input byte reaches `stdout` and
each output file without an intermediate buffer. The asynchronous events follow
the default behavior, except that `-i` ignores `SIGINT`.

## Options

| Option | Behavior |
| --- | --- |
| `-a` | Append the copy to each output file instead of truncating it |
| `-i` | Ignore the `SIGINT` signal |
| `--` | End option processing |

Without `-a`, `tee` truncates each existing output file and creates missing
output files with mode `0666` as modified by the current umask.

## Operands

`file` names an output file. Zero or more operands are allowed, and `tee`
supports at least 13 simultaneous output files. A `-` operand refers to a file
named `-`. The utility does not treat `-` as `stdout`.

## Environment

`tee` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`, and
`LC_MESSAGES`. `tee` defines no message catalogs.

## Input and Output

`tee` reads only `stdin` and writes unbuffered copies to `stdout` and to each
output file. `stdin` can be of any type, and binary data stays byte transparent.
`stderr` carries the usage diagnostic and the `perror()` diagnostic for files
that cannot be opened, written, or closed.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | The input was copied to all output files successfully |
| `1` | An option, file, `stdin`, or `stdout` error occurred |

By default, `SIGINT` terminates `tee` during the copy. The `-i` option makes
`tee` ignore `SIGINT` and finish the copy. A file that cannot be opened gives a
diagnostic, and `tee` continues the copy to `stdout` and the other valid files
with exit status `1`. A write or close error on one file disables only that
file, and the copy continues. A read error on `stdin` gives a diagnostic and
stops the copy with status `1`.

## Examples

```sh
sort input.txt | tee unsorted.txt
cat a.txt b.txt | tee -a all.txt
```

The first example saves the pipeline output in `unsorted.txt`. The second
example appends the copy to `all.txt`.

## See Also

- [cat](cat.md)
- [sh](sh.md)
- [Utilities Reference](index.md)
