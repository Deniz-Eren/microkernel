# :

Shell special built-in command. Null utility that expands its arguments and
returns zero.

## Synopsis

```sh
:
```

## Description

`:` (colon) is the null command. It expands each argument token and exits with
status `0` without using the results or running any command. Assignments and
other side effects inside the expansions still take effect.

## Options

The `:` utility takes no options.

## Operands

None. Extra argument tokens only provide expansion side effects, such as
`${VAR:=default}`, and the shell never uses their results.

## Environment

The utility reads no environment variables of its own.

## Input and Output

The utility produces no output and consumes no `stdin`.

## Exit Status

Always returns `0`.

## Examples

```sh
: ${VAR:=default}
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
