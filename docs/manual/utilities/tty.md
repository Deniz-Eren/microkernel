# tty

Print the pathname of the terminal connected to standard input.

## Synopsis

```sh
tty
```

## Description

`tty` calls `ttyname(STDIN_FILENO)` and prints the terminal device path (such as
`/dev/tty`) or `not a tty`.

## Options

Accepts no command-line options in the current build.

## Operands

`tty` takes no operands.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes the terminal name to `stdout`.

## Exit Status

`0` if `stdin` is a terminal. `1` if `stdin` is not a terminal.

## Examples

```sh
tty
```

## See Also

- [stty](stty.md)
- [Serial Consoles and PTYs](../administration/terminals.md)
- [Utilities Reference](index.md)
