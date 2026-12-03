# continue

Shell special built-in command. Skip to the next iteration of an enclosing loop.

## Synopsis

```sh
continue [n]
```

## Description

`continue` jumps directly to the next iteration of the `n`-th (default `1`)
enclosing `for`, `while`, or `until` loop.

## Options

Accepts no command-line options in the current build.

## Operands

Optional positive integer `n` selects the loop nesting depth.

## Environment

Uses no custom environment variables.

## Input and Output

Produces no output.

## Exit Status

Returns `0` on success or non-zero on invalid `n`.

## Examples

```sh
for x in 1 2 3; do [ "$x" = 2 ] && continue; echo "$x"; done
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
