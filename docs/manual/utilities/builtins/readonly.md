# readonly

Shell special built-in command. Mark shell variables as read-only.

## Synopsis

```sh
readonly [name[=value]...]
```

## Description

`readonly` sets the read-only attribute on variables so later assignments fail,
optionally setting initial values.

## Options

Accepts no command-line options in the current build.

## Operands

`name` or `name=value` specifies variables. With no operands, lists read-only
variables.

## Environment

Updates shell variable attributes.

## Input and Output

Writes read-only variable lines to `stdout` when called with no operands.

## Exit Status

`0` on success. Non-zero on invalid names or attempts to modify read-only
variables.

## Examples

```sh
readonly VERSION=1
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
