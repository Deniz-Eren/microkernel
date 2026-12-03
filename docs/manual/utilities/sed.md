# sed

Stream editor for filtering and transforming text.

## Synopsis

```sh
sed [-n] [-E | -r] [--] script [file...]
sed [-n] [-E | -r] [-e script]... [-f scriptfile]... [--] [file...]
```

## Description

`sed` reads input line by line and applies editing commands (`s`, `d`, `p`, `q`,
`a`, `i`, `c`, `y`, `h`, `H`, `g`, `G`, `x`, `n`, `N`, `b`, `t`).

## Options

| Option | Behavior |
| --- | --- |
| `-E / -r` | Use extended regular expressions |
| `-e script` | Add editing commands from `script` |
| `-f scriptfile` | Read editing commands from `scriptfile` |
| `-n` | Suppress automatic printing of pattern space |
| `--` | End option processing |

## Operands

`script` gives inline commands when `-e` and `-f` are absent. `file` lists input
paths.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Reads lines from input files or `stdin` and writes transformed output to
`stdout`.

## Exit Status

`0` on success. Non-zero on syntax or I/O errors.

## Examples

```sh
sed 's/foo/bar/g' /tmp/in.txt
sed -n '1,5p' /etc/ld.so.conf
```

## See Also

- [awk](awk.md)
- [grep](grep.md)
- [Utilities Reference](index.md)
