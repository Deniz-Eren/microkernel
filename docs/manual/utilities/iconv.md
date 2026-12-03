# iconv

Convert text between character encodings.

## Synopsis

```sh
iconv [-c] [-s] -f fromcode -t tocode [--] [file...]
iconv -l
```

## Description

`iconv` converts character streams between supported encodings using `libc`
`iconv_open()` and `iconv()`.

## Options

| Option | Behavior |
| --- | --- |
| `-c` | Omit invalid characters from output |
| `-f fromcode` | Specify input character encoding |
| `-l` | List supported character encodings |
| `-s` | Suppress diagnostic messages about invalid sequences |
| `-t tocode` | Specify output character encoding |
| `--` | End option processing |

## Operands

`file` lists input files (defaults to `stdin`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Reads input bytes and writes converted bytes to `stdout`.

## Exit Status

`0` on success. Non-zero on unsupported encodings or conversion failures.

## Examples

```sh
iconv -l
iconv -f UTF-8 -t ASCII /tmp/in.txt
```

## See Also

- [locale](locale.md)
- [tr](tr.md)
- [Utilities Reference](index.md)
