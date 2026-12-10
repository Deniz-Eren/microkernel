# tty

Print the pathname of the terminal connected to standard input.

## Synopsis

```sh
tty
```

## Description

`tty` calls `ttyname(STDIN_FILENO)` and writes the terminal pathname in the
format `"%s\n"`. If `stdin` is not a terminal, `tty` writes `not a tty\n`. The
utility examines `stdin` but reads no input data from it. The asynchronous
events follow the default behavior.

## Options

`tty` accepts no command-line options. An unknown option or any operand writes a
usage diagnostic to `stderr` and gives exit status `2`.

The `--` argument ends option processing. Every argument after `--` counts as an
operand, and `tty` accepts no operands.

## Operands

`tty` takes no operands.

## Environment

`tty` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`, and
`LC_MESSAGES`. `tty` defines no message catalogs.

## Input and Output

`tty` reads no input files and writes no output files. It writes the terminal
pathname or `not a tty` to `stdout`. A `stdout` write error writes a `stdout`
diagnostic to `stderr`.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | `stdin` is a terminal and the pathname printed successfully |
| `1` | `stdin` is not a terminal and the message printed successfully |
| `2` | An option, operand, or `stdout` error occurred |

## Examples

```sh
tty
tty --
```

The first example prints the terminal pathname on a terminal `stdin`. The second
example uses the end-of-options form with the same result.

## See Also

- [stty](stty.md)
- [Serial Consoles and PTYs](../administration/terminals.md)
- [Utilities Reference](index.md)
