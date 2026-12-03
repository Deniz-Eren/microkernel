# tabs

Set terminal hardware tab stops.

## Synopsis

```sh
tabs [-T type] [tabspec]
```

## Description

`tabs` emits terminal escape sequences to clear and configure tab-stop positions
on the active terminal.

## Options

| Option | Behavior |
| --- | --- |
| `-T type` | Specify terminal type name |

## Operands

`tabspec` sets a uniform increment (`-n`) or comma-separated column stops
(default `-8`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes terminal tab-stop control sequences to `stdout`.

## Exit Status

`0` on success. Non-zero on invalid tab specifications.

## Examples

```sh
tabs -4
tabs 1,9,17,25
```

## See Also

- [expand](expand.md)
- [tput](tput.md)
- [Utilities Reference](index.md)
