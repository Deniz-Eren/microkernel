# exec

Shell special built-in command. Replace the shell image with another command or
apply redirections.

## Synopsis

```sh
exec [command [argument...]]
```

## Description

`exec` replaces the current `sh` process with `command` via `execve()`. With
only redirections, it applies them to the active shell.

## Options

Accepts no command-line options in the current build.

## Operands

`command` and `argument` specify the executable to replace `sh`.

## Environment

Uses `PATH` to locate `command`.

## Input and Output

Applies any specified file descriptor redirections to the shell process.

## Exit Status

Does not return on successful `exec`. Returns `126` or `127` on failure.

## Examples

```sh
exec /boot/sh -c 'echo replaced'
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
