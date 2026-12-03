# cd

Shell regular built-in command. Change the shell current working directory.

## Synopsis

```sh
cd [directory]
```

## Description

`cd` changes the working directory of the shell to `directory` (or `$HOME` when
omitted) and updates `PWD` and `OLDPWD`.

## Options

Accepts no command-line options in the current build.

## Operands

`directory` is the target path (use `-` to return to `$OLDPWD`).

## Environment

Reads `HOME` and `OLDPWD`, and updates `PWD` and `OLDPWD`.

## Input and Output

Prints the new directory when invoked as `cd -`. Writes errors to `stderr`.

## Exit Status

`0` on success. Non-zero if changing directories fails.

## Examples

```sh
cd /tmp
cd -
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
