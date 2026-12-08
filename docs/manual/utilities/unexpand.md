# unexpand

Convert spaces into tab characters.

## Synopsis

```sh
unexpand [-a|-t tablist] [file...]
```

## Description

`unexpand` reads each input line and converts leading blanks into the maximum
tabs and the minimum spaces for the same column positions. Default tab stops
occur every eight columns. The asynchronous events follow the default behavior.

## Options

| Option | Behavior |
| --- | --- |
| `-a` | Convert every run of two or more blanks |
| `-t tablist` | Set a uniform width or a strictly increasing stop list |
| `--` | End option processing |

## Operands

`file` lists input paths. `unexpand` reads `stdin` when it has no operands, and
a `-` operand selects `stdin`. Each `tablist` item is a positive decimal column.
Items join with commas, spaces, or tabs and must increase. The `-t` option
implies `-a`. A single space never becomes a tab.

## Environment

`unexpand` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`,
and `LC_MESSAGES`. `unexpand` defines no message catalogs.

## Input and Output

`unexpand` reads only the input files and `stdin`. It writes no output files.
`stdout` carries the tab-compressed text, and a backspace decrements the column
count. `stderr` carries usage diagnostics for bad options and the `perror()`
diagnostic for files that cannot be opened or read.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | All input was processed successfully |
| `1` | An option, operand, input, or `stdout` error occurred |

## Examples

```sh
unexpand -a -t 4 /tmp/code.c
```

The example converts every blank run with uniform 4-column stops.

## See Also

- [expand](expand.md)
- [tabs](tabs.md)
- [Utilities Reference](index.md)
