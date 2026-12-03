# comm

Compare two sorted files line by line.

## Synopsis

```sh
comm [-1] [-2] [-3] file1 file2
```

## Description

`comm` reads two sorted files and outputs three tab-separated columns: lines
unique to `file1`, unique to `file2`, and common to both.

## Options

| Option | Behavior |
| --- | --- |
| `-1` | Suppress lines unique to `file1` |
| `-2` | Suppress lines unique to `file2` |
| `-3` | Suppress lines common to both files |

## Operands

`file1` and `file2` are the two sorted input files (use `-` for `stdin`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Reads both inputs and writes selected columns to `stdout`.

## Exit Status

`0` on success. Non-zero if either file fails to open.

## Examples

```sh
comm -12 /tmp/a.txt /tmp/b.txt
```

## See Also

- [diff](diff.md)
- [sort](sort.md)
- [Utilities Reference](index.md)
