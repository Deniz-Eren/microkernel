# expand

Convert tab characters into spaces.

## Synopsis

```sh
expand [-t tablist] [file...]
```

## Description

`expand` reads each input line and replaces horizontal tabs with spaces to the
next default 8-column stop or a custom tab stop. The asynchronous events follow
the default behavior.

## Options

| Option | Behavior |
| --- | --- |
| `-t tablist` | Set a uniform width or a strictly increasing stop list |
| `--` | End option processing |

## Operands

`file` lists input paths. `expand` reads `stdin` when it has no operands, and a
`-` operand selects `stdin`. Each `tablist` item is a positive decimal column.
Items join with commas, spaces, or tabs and must increase.

## Environment

`expand` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_COLLATE`,
`LC_CTYPE`, and `LC_MESSAGES`. `expand` defines no message catalogs.

## Input and Output

`expand` reads only the input files and `stdin`. It writes no output files.
`stdout` carries the space-expanded text, and a backspace decrements the column
count. `stderr` carries usage diagnostics for bad options and the `perror()`
diagnostic for files that cannot be opened or read.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | All input was processed successfully |
| `1` | An option, operand, input, or `stdout` error occurred |

## Examples

```sh
expand -t 4 /tmp/code.c
```

The example expands tabs to spaces with uniform 4-column stops.

## See Also

- [unexpand](unexpand.md)
- [tabs](tabs.md)
- [Utilities Reference](index.md)
