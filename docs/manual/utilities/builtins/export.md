# export

Shell special built-in command. Mark shell variables for export to child
processes.

## Synopsis

```sh
export [name[=value]...]
```

## Description

`export` marks variables so child commands inherit them in their environment,
optionally assigning new values.

## Options

Accepts no command-line options in the current build.

## Operands

`name` or `name=value` identifies variables to export. With no operands, lists
exported variables.

## Environment

Updates the exported process environment.

## Input and Output

Writes exported variable lines to `stdout` when called with no operands.

## Exit Status

`0` on success. Non-zero on invalid variable names.

## Examples

```sh
export PATH=/boot:/bin
export LANG=C
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
