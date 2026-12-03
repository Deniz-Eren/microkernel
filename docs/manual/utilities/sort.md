# sort

Sort, merge, or verify order of text lines.

## Synopsis

```sh
sort [-b] [-c | -C] [-d] [-f] [-i] [-m] [-n] [-r] [-u] \
  [-k keydef]... [-o outfile] [-t char] [file...]
```

## Description

`sort` orders lines from input files or `stdin` according to lexicographic,
numeric, folded-case, or multi-key rules.

## Options

| Option | Behavior |
| --- | --- |
| `-b` | Ignore leading blanks in sort keys |
| `-c` | Check if input is sorted and report the first out-of-order line |
| `-C` | Check if input is sorted quietly (exit status only) |
| `-d` | Consider only blanks and alphanumeric characters |
| `-f` | Fold lowercase letters to uppercase |
| `-i` | Ignore non-printable characters |
| `-k keydef` | Define a sort key field and character range |
| `-m` | Merge already sorted input files |
| `-n` | Compare fields by numeric value |
| `-o outfile` | Write sorted output to `outfile` |
| `-r` | Reverse comparison order |
| `-t char` | Use `char` as field separator |
| `-u` | Output only unique sort keys |

## Operands

`file` lists input files (defaults to `stdin`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes sorted lines to `stdout` or `-o outfile`.

## Exit Status

`0` on success (or sorted input for `-c`/`-C`). `1` if unsorted (`-c`/`-C`).
`>1` on errors.

## Examples

```sh
sort -n /tmp/nums.txt
sort -t: -k2,2 -u /tmp/data.txt
```

## See Also

- [uniq](uniq.md)
- [comm](comm.md)
- [Utilities Reference](index.md)
