# :

Shell special built-in command. Null utility that expands its arguments and
returns zero.

## Synopsis

```sh
: [argument...]
```

## Description

`:` (colon) is the null command. It expands each argument token and exits with
status `0` without using the results or running any command. Assignments and
other side effects inside the expansions still take effect.

## Options

The `:` utility supports no options. It does not recognize `--` as an
end-of-options delimiter, so `--` stays an ordinary operand token.

## Operands

None. Argument tokens only provide expansion side effects, such as
`${VAR:=default}`, and the shell never uses their results.

As a special built-in, `:` keeps the variable assignments that precede it. In
`FOO=bar :`, the variable `FOO` keeps the value `bar` after the command ends.

The utility itself never fails. A redirection error on `:` exits a
non-interactive `sh` with a non-zero status. An interactive `sh` writes a
diagnostic to `stderr` and continues.

## Environment

The utility reads no environment variables of its own.

## Input and Output

The utility produces no output and consumes no `stdin`. It writes nothing to
`stderr`.

## Exit Status

Always returns `0`.

## Examples

```sh
: ${VAR:=default}
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
