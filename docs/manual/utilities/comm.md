# comm

Compare two sorted files line by line.

## Synopsis

```sh
comm [-1 | -2 | -3] file1 file2
```

## Description

`comm` reads `file1` and `file2`, which must be ordered in the current collating
sequence, and writes three text columns to `stdout`. Column 1 carries lines only
in `file1`, column 2 carries lines only in `file2`, and column 3 carries lines
in both files. The asynchronous events follow the default behavior.

## Options

| Option | Behavior |
| --- | --- |
| `-1` | Suppress the column of lines unique to `file1` |
| `-2` | Suppress the column of lines unique to `file2` |
| `-3` | Suppress the column of lines common to both files |
| `--` | End option processing |

## Operands

`file1` and `file2` name the two input paths. A `-` operand selects `stdin`. The
results are undefined when both operands refer to `stdin`.

## Environment

`comm` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_COLLATE`,
`LC_CTYPE`, and `LC_MESSAGES`. `LC_COLLATE` names the collating sequence that
the input files used when they were sorted. `comm` defines no message catalogs.

## Input and Output

`comm` reads only the two input files and `stdin` for a `-` operand. It writes
no output files. `stdout` carries the selected lines. A column 1 line uses the
`"%s\n"` format. A column 2 line uses one leading tab when `-1` is not selected.

A column 3 line uses two leading tabs when both `-1` and `-2` are not selected.
It uses one leading tab when exactly one of them is selected, and no leading tab
when both are selected. `stderr` carries usage diagnostics for bad options or
operand counts and the `perror()` diagnostic for files that cannot be opened or
read.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | Both input files were compared successfully |
| `>0` | An operand, input, or `stdout` error occurred |

## Examples

```sh
comm -12 /tmp/a.txt /tmp/b.txt
comm -23 /tmp/a.txt /tmp/b.txt
```

The first example prints the lines common to both files. The second example
prints the lines unique to `file1`.

## See Also

- [cmp](cmp.md)
- [diff](diff.md)
- [sort](sort.md)
- [Utilities Reference](index.md)
