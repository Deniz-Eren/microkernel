# pwd

Shell regular built-in command. Print the current working directory pathname.

## Synopsis

```sh
pwd
```

## Description

`pwd` calls `getcwd()` and prints the absolute pathname of the current working
directory.

## Options

Accepts no command-line options in the current build.

## Operands

`pwd` takes no required operands.

## Environment

Uses the active working directory state.

## Input and Output

Writes the current directory path followed by a newline to `stdout`.

## Exit Status

`0` on success. Non-zero if `getcwd()` fails.

## Examples

```sh
pwd
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
