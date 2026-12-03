# fold

Wrap input lines to a specified width.

## Synopsis

```sh
fold [-b] [-s] [-w width] [file...]
```

## Description

`fold` breaks long input lines so no output line exceeds `width` columns
(default `80`).

## Options

| Option | Behavior |
| --- | --- |
| `-b` | Count line width in bytes instead of display columns |
| `-s` | Break lines at the last blank character within width |
| `-w width` | Set maximum output line width (default `80`) |

## Operands

`file` lists input files (defaults to `stdin`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Reads lines from files or `stdin` and writes wrapped lines to `stdout`.

## Exit Status

`0` on success. Non-zero on invalid width or I/O errors.

## Examples

```sh
fold -s -w 60 /tmp/notes.txt
```

## See Also

- [pr](pr.md)
- [expand](expand.md)
- [Utilities Reference](index.md)
