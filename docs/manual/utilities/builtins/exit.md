# exit

Shell special built-in command. Terminate the current shell process.

## Synopsis

```sh
exit [n]
```

## Description

`exit` runs any registered `EXIT` trap and terminates `sh` with status `n`
(defaults to the last command status `$?`).

## Options

Accepts no command-line options in the current build.

## Operands

Optional integer `n` sets the shell exit status (`n & 255`).

## Environment

Uses no custom environment variables.

## Input and Output

Produces no output.

## Exit Status

Exits the shell with status `n`.

## Examples

```sh
exit 0
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
