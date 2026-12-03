# :

Shell special built-in command. Evaluate arguments for side effects and return
zero.

## Synopsis

```sh
: [argument...]
```

## Description

`:` expands its arguments and exits with status `0` without performing any other
action.

## Options

Accepts no command-line options in the current build.

## Operands

Optional `argument` tokens undergo normal shell expansion.

## Environment

Uses no custom environment variables.

## Input and Output

Produces no output.

## Exit Status

Always returns `0`.

## Examples

```sh
: ${VAR:=default}
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
