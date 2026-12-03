# eval

Shell special built-in command. Concatenate arguments and execute them as a
shell command.

## Synopsis

```sh
eval [argument...]
```

## Description

`eval` joins its expanded arguments with spaces and parses and executes the
resulting string in the active shell.

## Options

Accepts no command-line options in the current build.

## Operands

`argument` strings form the command text to evaluate.

## Environment

Uses the active shell variables and environment.

## Input and Output

Uses the active shell standard streams.

## Exit Status

Returns the exit status of the evaluated command (or `0` when empty).

## Examples

```sh
cmd='echo hi'
eval "$cmd"
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
