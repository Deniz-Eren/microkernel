# cmp

Compare two files byte by byte.

## Synopsis

```sh
cmp [-l | -s] file1 file2
```

## Description

`cmp` compares `file1` and `file2` byte by byte and writes no output when the
files are the same. In the default mode, `cmp` writes the byte number and line
number of the first difference to `stdout`. Bytes and lines start at 1. With
`-l`, `cmp` writes the byte number and the differing octal byte values for each
difference. With `-s`, `cmp` writes nothing when the files differ and reports
the result through the exit status only. The asynchronous events follow the
default behavior.

## Options

| Option | Behavior |
| --- | --- |
| `-l` | Write `"%d %o %o\n"` for each differing byte |
| `-s` | Report differences through the exit status only |
| `--` | End option processing |

## Operands

`file1` and `file2` name the two input paths. A `-` operand selects `stdin`. The
results are undefined when both operands refer to `stdin`.

## Environment

`cmp` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`, and
`LC_MESSAGES`. It also calls `catopen("cmp", NL_CAT_LOCALE)` so `NLSPATH`
resolves localized diagnostic message catalogs when present, and falls back to
English diagnostics when no catalog is installed.

## Input and Output

`cmp` reads only the two input files and `stdin` for a `-` operand. It writes no
output files. `stdout` carries the comparison result in the `"%s %s differ: char
%d, line %d\n"` format in the POSIX locale. `stderr` carries the `"cmp: EOF on
%s\n"` diagnostic when one file ends before the other and usage diagnostics for
bad options or operand counts. The `-s` option suppresses output when the files
differ.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | The files are identical |
| `1` | The files are different |
| `>1` | An error occurred |

## Examples

```sh
cmp /tmp/a.bin /tmp/b.bin
cmp -s /tmp/a.txt /tmp/b.txt
```

The first example prints the first difference or an `EOF` diagnostic. The second
example stays silent and shows the result through the exit status.

## See Also

- [diff](diff.md)
- [comm](comm.md)
- [Utilities Reference](index.md)
