# unexpand

Convert spaces into tab characters.

## Synopsis

```sh
unexpand [-a] [-t tablist] [file...]
```

## Description

`unexpand` converts leading spaces (or all eligible spaces with `-a`) into tabs
using 8-column or custom tab stops.

## Options

| Option | Behavior |
| --- | --- |
| `-a` | Convert all runs of two or more spaces ending at tab stops |
| `-t tablist` | Set uniform tab width or comma-separated tab stops |

## Operands

`file` lists input files (defaults to `stdin`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Reads lines from inputs and writes tab-compressed lines to `stdout`.

## Exit Status

`0` on success. Non-zero on invalid tablist or I/O errors.

## Examples

```sh
unexpand -a -t 4 /tmp/code.c
```

## See Also

- [expand](expand.md)
- [tabs](tabs.md)
- [Utilities Reference](index.md)
