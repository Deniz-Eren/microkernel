# alias

Shell regular built-in command. Define or display command aliases.

## Synopsis

```sh
alias [name[=value]...]
```

## Description

`alias` creates or updates command aliases in the active shell, or lists
existing aliases when called with no assignments.

## Options

Accepts no command-line options in the current build.

## Operands

`name=value` defines an alias. `name` prints one alias definition.

## Environment

Uses no custom environment variables.

## Input and Output

Writes `alias name='value'` definitions to `stdout`.

## Exit Status

`0` on success. Non-zero if a queried alias name is not found.

## Examples

```sh
alias ll='ls -l'
alias
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
