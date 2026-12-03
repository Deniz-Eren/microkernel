# unset

Shell special built-in command. Unset shell variables or functions.

## Synopsis

```sh
unset [-v | -f] name...
```

## Description

`unset` removes variables (`-v`, default) or shell functions (`-f`) from the
active shell environment.

## Options

| Option | Behavior |
| --- | --- |
| `-f` | Remove shell functions |
| `-v` | Remove shell variables (default) |

## Operands

`name` lists variable or function names to remove.

## Environment

Removes matching exported variables from the environment.

## Input and Output

Produces no `stdout` output on success. Writes errors to `stderr`.

## Exit Status

`0` on success. Non-zero if a target variable is read-only.

## Examples

```sh
unset TMPVAR
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
