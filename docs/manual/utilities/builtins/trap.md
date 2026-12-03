# trap

Shell special built-in command. Register or display signal and exit handlers.

## Synopsis

```sh
trap [--] [action condition...]
```

## Description

`trap` binds shell command `action` to `EXIT` or signal conditions (such as
`INT`, `TERM`, `HUP`). Using `-` resets the trap to default.

## Options

| Option | Behavior |
| --- | --- |
| `--` | End option processing |

## Operands

`action` is the command string (or `-` to reset, `''` to ignore). `condition`
lists signal names or numbers.

## Environment

Uses no custom environment variables.

## Input and Output

Prints active trap definitions to `stdout` when called with no operands.

## Exit Status

`0` on success. Non-zero on unknown signal names.

## Examples

```sh
trap 'rm -f /tmp/lock' EXIT
trap '' INT
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
