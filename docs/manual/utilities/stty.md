# stty

Display or change terminal line discipline settings.

## Synopsis

```sh
stty [-a | -g] [--] [operand...]
```

## Description

`stty` queries or updates `termios` settings on `stdin` through `ttyserv`,
including `raw`, `-raw`, `echo`, `-echo`, `icanon`, `isig`, and `rows`/`cols`.

## Options

| Option | Behavior |
| --- | --- |
| `-a` | Display all current terminal settings in readable form |
| `-g` | Display current settings in compact storable form |
| `--` | End option processing |

## Operands

`operand` lists terminal mode keywords (such as `raw`, `-raw`, `echo`, `-echo`,
`sane`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Queries or configures the terminal attached to `stdin` and writes status to
`stdout`.

## Exit Status

`0` on success. Non-zero if `stdin` is not a terminal or an operand is invalid.

## Examples

```sh
stty -a
stty -echo
```

## See Also

- [tty](tty.md)
- [Serial Consoles and PTYs](../administration/terminals.md)
- [Utilities Reference](index.md)
