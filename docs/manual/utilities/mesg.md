# mesg

Permit or deny write messages to the current terminal.

## Synopsis

```sh
mesg [--] [y | n]
```

## Description

`mesg` inspects or updates group-write permission on the controlling terminal
device to control incoming `write` messages.

## Options

| Option | Behavior |
| --- | --- |
| `--` | End option processing |

## Operands

`y` allows messages. `n` denies messages. With no operand, `mesg` prints `is y`
or `is n`.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes current status (`is y` or `is n`) to `stdout` when queried.

## Exit Status

`0` if messages are allowed. `1` if messages are denied. `>1` on errors.

## Examples

```sh
mesg
mesg n
```

## See Also

- [write](write.md)
- [tty](tty.md)
- [Utilities Reference](index.md)
