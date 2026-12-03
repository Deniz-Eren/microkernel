# join

Join lines of two sorted files on a common field.

## Synopsis

```sh
join [-1 field] [-2 field] [-a filenum] [-e string] [-i] \
  [-o list] [-t char] [-v filenum] file1 file2
```

## Description

`join` merges lines from two sorted files whenever their selected join fields
match.

## Options

| Option | Behavior |
| --- | --- |
| `-1 field` | Join on `field` (1-based) of `file1` |
| `-2 field` | Join on `field` (1-based) of `file2` |
| `-a filenum` | Include unpairable lines from file `1` or `2` |
| `-e string` | Replace empty output fields with `string` |
| `-i` | Ignore case when comparing join fields |
| `-o list` | Format output fields using `filenum.field` specifications |
| `-t char` | Use `char` as input and output field separator |
| `-v filenum` | Print only unpairable lines from file `1` or `2` |

## Operands

`file1` and `file2` specify the two sorted input files.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes joined records to `stdout` and errors to `stderr`.

## Exit Status

`0` on success. Non-zero on bad options or file errors.

## Examples

```sh
join -t: -1 1 -2 1 /tmp/a.txt /tmp/b.txt
```

## See Also

- [paste](paste.md)
- [sort](sort.md)
- [Utilities Reference](index.md)
