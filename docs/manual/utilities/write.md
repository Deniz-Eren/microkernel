# write

Send a message to another user terminal.

## Synopsis

```sh
write [--] user [terminal]
```

## Description

`write` copies lines from `stdin` to the target user terminal device when
terminal write permission (`mesg y`) allows it.

## Options

| Option | Behavior |
| --- | --- |
| `--` | End option processing |

## Operands

`user` names the recipient. Optional `terminal` selects a specific terminal
device.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Reads text from `stdin` until EOF and writes it to the recipient terminal.

## Exit Status

`0` on success. Non-zero if the target terminal cannot be opened or refuses
messages.

## Examples

```sh
echo 'build complete' | write root /dev/tty
```

## See Also

- [mesg](mesg.md)
- [mailx](mailx.md)
- [Utilities Reference](index.md)
