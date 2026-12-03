# tput

Emit terminal control sequences for named capabilities.

## Synopsis

```sh
tput [-T type] operand...
```

## Description

`tput` outputs standard ANSI/VT100 terminal control sequences for capabilities
such as `clear`, `sgr0`, `bold`, `cup`, `cols`, and `lines`.

## Options

| Option | Behavior |
| --- | --- |
| `-T type` | Override the terminal type instead of `$TERM` |

## Operands

`operand` names a terminal capability and optional numeric parameters (such as
`cup 0 0`).

## Environment

`TERM` sets the default terminal type when `-T` is omitted.

## Input and Output

Writes escape sequences or numeric capability values to `stdout`.

## Exit Status

`0` on success. Non-zero for unknown capabilities or invalid options.

## Examples

```sh
tput clear
tput bold
```

## See Also

- [tabs](tabs.md)
- [stty](stty.md)
- [Utilities Reference](index.md)
