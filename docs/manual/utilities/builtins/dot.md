# .

Shell special built-in command. Read and execute commands from a file in the
current shell.

## Synopsis

```sh
. file
```

## Description

`.` (dot) opens `file` (searching `$PATH` if no slash appears) and executes its
commands in the active `sh` environment.

## Options

Accepts no command-line options in the current build.

## Operands

`file` names the script file to source.

## Environment

Uses `PATH` when `file` contains no `/` character.

## Input and Output

Executes commands using the active shell streams.

## Exit Status

Returns the exit status of the last command in `file` (or non-zero if `file`
cannot be opened).

## Examples

```sh
. /tmp/env.sh
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
