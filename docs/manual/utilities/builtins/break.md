# break

Shell special built-in command. Exit from enclosing `for`, `while`, or `until`
loops.

## Synopsis

```sh
break [n]
```

## Description

`break` exits `n` (default `1`) enclosing shell loops immediately.

## Options

Accepts no command-line options in the current build.

## Operands

Optional positive integer `n` selects how many nested loops to exit.

## Environment

Uses no custom environment variables.

## Input and Output

Produces no output.

## Exit Status

Returns `0` on success or non-zero on invalid `n`.

## Examples

```sh
for x in 1 2 3; do [ "$x" = 2 ] && break; echo "$x"; done
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
