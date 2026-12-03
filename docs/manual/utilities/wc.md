# wc

Count lines, words, and bytes in files.

## Synopsis

```sh
wc [-l] [-w] [-c] [file...]
```

## Description

`wc` counts newline characters (`-l`), whitespace-separated words (`-w`), and
bytes (`-c`) for each input file or `stdin`.

## Options

| Option | Behavior |
| --- | --- |
| `-c` | Print byte counts |
| `-l` | Print newline counts |
| `-w` | Print word counts |

## Operands

`file` lists input paths (defaults to `stdin`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes counts per file (plus a `total` row for multiple files) to `stdout`.

## Exit Status

`0` on success. Non-zero if an input file cannot be opened.

## Examples

```sh
wc -l /etc/ld.so.conf
wc /tmp/a.txt /tmp/b.txt
```

## See Also

- [cksum](cksum.md)
- [cat](cat.md)
- [Utilities Reference](index.md)
