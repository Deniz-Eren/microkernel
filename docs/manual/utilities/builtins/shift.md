# shift

Shell special built-in command. Shift positional parameters down by `n`
positions.

## Synopsis

```sh
shift [n]
```

## Description

`shift` discards the first `n` (default `1`) positional parameters and renumbers
remaining parameters starting at `$1`.

## Options

Accepts no command-line options in the current build.

## Operands

Optional non-negative integer `n` specifies how many parameters to shift.

## Environment

Updates `$#` and `$1..$N`.

## Input and Output

Produces no output.

## Exit Status

`0` on success. Non-zero if `n` exceeds `$#`.

## Examples

```sh
set -- a b c; shift; echo "$1"
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
