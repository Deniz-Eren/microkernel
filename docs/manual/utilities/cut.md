# cut

Extract selected byte, character, or field ranges from lines.

## Synopsis

```sh
cut -b list [-n] [file...]
cut -c list [file...]
cut -f list [-d delim] [-s] [file...]
```

## Description

`cut` extracts specified bytes, characters, or delimiter-separated fields from
each line of input.

## Options

| Option | Behavior |
| --- | --- |
| `-b list` | Select byte positions or ranges |
| `-c list` | Select character positions or ranges |
| `-d delim` | Use `delim` as the field delimiter for `-f` (default tab) |
| `-f list` | Select field numbers or ranges |
| `-n` | Do not split multi-byte characters with `-b` |
| `-s` | Suppress lines that contain no field delimiter |

## Operands

`file` lists input files (defaults to `stdin`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Reads lines from files or `stdin` and writes extracted slices to `stdout`.

## Exit Status

`0` on success. Non-zero on invalid option combinations or I/O errors.

## Examples

```sh
cut -d: -f1,3 /tmp/table.txt
cut -c1-8 /tmp/log.txt
```

## See Also

- [paste](paste.md)
- [awk](awk.md)
- [Utilities Reference](index.md)
