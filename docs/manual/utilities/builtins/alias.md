# alias

Shell regular built-in command. Define or display command aliases.

## Synopsis

```sh
alias [alias-name[=string]...]
alias -- [alias-name[=string]...]
```

## Description

`alias` creates or redefines command aliases in the active shell, or writes the
values of existing aliases to `stdout`. An alias value replaces the command word
when the shell later reads the name in a command position.

A definition affects the current shell execution environment and the subshells
of the current shell. A definition does not affect the parent process of the
shell or the environment of any utility that the shell starts.

The shell expands aliases when it reads a command word. A definition that runs
in one command list therefore also applies to the words of later commands in the
same list. A quoted name is never alias-expanded.

## Options

The `alias` utility supports no options. A first `--` argument marks the end of
options and the shell discards it. Because no options exist, the shell treats a
first word such as `-0` as a name operand.

## Operands

`alias-name=string` assigns `string` to the alias `alias-name`. An empty
`string` defines an alias with an empty value. `alias-name` alone writes the
definition of that alias to `stdout`. With no operands, `alias` writes all alias
definitions.

## Environment

The `LANG`, `LC_ALL`, `LC_CTYPE`, `LC_MESSAGES`, and XSI `NLSPATH` variables
follow the internationalization rules of XBD Chapter 8. `alias` calls
`setlocale(LC_ALL, "")` and `catopen("alias", NL_CAT_LOCALE)` so those variables
affect the format and contents of diagnostic messages. `alias` uses no other
environment variables.

## Input and Output

`stdin` is not used. The shell writes each displayed definition as
`name='value'` to `stdout`. The shell quotes `value` so that the output is
suitable for reinput to the shell. The shell writes diagnostic messages to
`stderr`. Input files and output files do not apply.

## Exit Status

`0` on successful completion. `>0` when a `name` operand has no alias definition
or when an error occurs.

## Examples

```sh
alias ll='ls -l'
alias
alias ll
alias -- -0='-0 '
```

## See Also

- [Shell Built-In Commands](index.md)
- [unalias](unalias.md)
- [sh](../sh.md)
