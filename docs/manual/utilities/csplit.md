# csplit

Split a file into sections determined by context.

## Synopsis

```sh
csplit [-ks] [-f prefix] [-n number] file arg...
```

## Description

`csplit` splits `file` into numbered output files based on line-number or
regular-expression split rules.

## Options

- `-f prefix`: Set the output filename prefix (default `xx`).
- `-k`: Keep created output files if an error occurs.
- `-n number`: Set the number of decimal digits in output suffixes (default
  `2`).
- `-s`: Suppress output byte-count lines.

## Operands

`file` is the input file (or `-` for `stdin`). `arg` lists line numbers,
`/regex/`, `%regex%`, or `{count}` repeat counts.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes split sections to output files and byte counts to `stdout` unless `-s` is
set.

## Exit Status

`0` on success. Non-zero on match failure or I/O errors.

## Examples

```sh
csplit -f /tmp/part /tmp/doc.txt 10
```

## See Also

- [split](split.md)
- [sed](sed.md)
- [Utilities Reference](index.md)
