# expand

Convert tab characters into spaces.

## Synopsis

```sh
expand [-t tablist] [file...]
```

## Description

`expand` replaces horizontal tab characters with spaces according to default
8-column stops or custom tab stops.

## Options

- `-t tablist`: Set uniform tab width or a comma-separated list of column stops.

## Operands

`file` lists input files (defaults to `stdin`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Reads lines from files or `stdin` and writes space-expanded text to `stdout`.

## Exit Status

`0` on success. Non-zero on invalid tablist or I/O errors.

## Examples

```sh
expand -t 4 /tmp/code.c
```

## See Also

- [unexpand](unexpand.md)
- [tabs](tabs.md)
- [Utilities Reference](index.md)
