# strings

Find printable character strings in binary files.

## Synopsis

```sh
strings [-a] [-n number] [-t format] [file...]
```

## Description

`strings` scans binary or text files and prints sequences of at least `number`
(default `4`) printable characters.

## Options

| Option | Behavior |
| --- | --- |
| `-a` | Scan the entire file rather than only initialized data sections |
| `-n number` | Set minimum string length (default `4`) |
| `-t format` | Prefix each string with its byte offset (`d`, `o`, or `x`) |

## Operands

`file` lists input files (defaults to `stdin`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes discovered strings to `stdout` and errors to `stderr`.

## Exit Status

`0` on success. Non-zero on invalid options or file errors.

## Examples

```sh
strings -n 6 /boot/sh | head -n 10
```

## See Also

- [file](file.md)
- [grep](grep.md)
- [Utilities Reference](index.md)
