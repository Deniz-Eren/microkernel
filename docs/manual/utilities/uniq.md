# uniq

Report or filter adjacent duplicate lines.

## Synopsis

```sh
uniq [-c] [-d | -u] [-i] [-f fields] [-s chars] [input_file [output_file]]
```

## Description

`uniq` filters consecutive matching lines from sorted input and optionally
counts occurrences (`-c`) or skips leading fields/characters.

## Options

| Option | Behavior |
| --- | --- |
| `-c` | Prefix each output line with its occurrence count |
| `-d` | Print only repeated lines |
| `-f fields` | Skip the first `fields` whitespace-delimited fields |
| `-i` | Ignore letter case during comparison |
| `-s chars` | Skip the first `chars` characters after any skipped fields |
| `-u` | Print only non-repeated lines |

## Operands

`input_file` defaults to `stdin`. `output_file` defaults to `stdout`.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Reads lines from `input_file` and writes filtered lines to `output_file`.

## Exit Status

`0` on success. Non-zero on invalid options or file errors.

## Examples

```sh
sort /tmp/names.txt | uniq -c
```

## See Also

- [sort](sort.md)
- [comm](comm.md)
- [Utilities Reference](index.md)
