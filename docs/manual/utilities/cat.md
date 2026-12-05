# cat

Concatenate and print files to standard output.

## Synopsis

```sh
cat [-u] [file...]
```

## Description

`cat` reads files in sequence and writes their contents to `stdout` in the same
sequence. With no `file` operands, `cat` reads `stdin`. The asynchronous events
follow the default behavior, so the default action ends `cat` for signals such
as `SIGINT`.

## Options

| Option | Behavior |
| --- | --- |
| `-u` | Write each input byte to `stdout` without delay, as it is read |

This build writes output without buffering with and without `-u`.

## Operands

`file` names an input pathname of any file type. The operand `-` reads `stdin`
at that point in the sequence. `cat` accepts multiple `-` operands and keeps
`stdin` open between them.

## Environment

`cat` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`, and
`LC_MESSAGES`. It also calls `catopen("cat", NL_CAT_LOCALE)` so `NLSPATH`
resolves localized diagnostic message catalogs when present, and falls back to
English diagnostics when no catalog is installed.

## Input and Output

Input files can be any file type. `stdout` carries only the bytes read from the
input files. `stderr` carries only diagnostic messages, such as a message for a
file that `cat` cannot open or read.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | All input files were output successfully |
| `>0` | An error occurred |

## Examples

```sh
cat /etc/ld.so.conf
cat /tmp/a.txt - /tmp/b.txt > /tmp/all.txt
```

The second example copies `stdin` between the two files.

## See Also

- [head](head.md)
- [tail](tail.md)
- [Utilities Reference](index.md)
