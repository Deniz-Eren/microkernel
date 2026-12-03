# unalias

Shell regular built-in command. Remove alias definitions from the active shell.

## Synopsis

```sh
unalias [-a] name...
```

## Description

`unalias` deletes specified command aliases (or all aliases with `-a`) from the
shell alias table.

## Options

| Option | Behavior |
| --- | --- |
| `-a` | Remove all active alias definitions |

## Operands

`name` lists alias names to remove.

## Environment

Uses no custom environment variables.

## Input and Output

Produces no `stdout` output on success. Writes errors to `stderr`.

## Exit Status

`0` on success. Non-zero if a named alias does not exist.

## Examples

```sh
unalias ll
unalias -a
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
