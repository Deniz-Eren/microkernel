# times

Shell special built-in command. Display accumulated shell and child CPU times.

## Synopsis

```sh
times
```

## Description

`times` calls `times()` and prints user and system CPU time for the shell
process and its completed children.

## Options

Accepts no command-line options in the current build.

## Operands

`times` takes no operands.

## Environment

Uses no custom environment variables.

## Input and Output

Writes two lines of `XmY.ZZZs` CPU times to `stdout`.

## Exit Status

Always returns `0`.

## Examples

```sh
times
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
