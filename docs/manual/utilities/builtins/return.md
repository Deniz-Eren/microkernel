# return

Shell special built-in command. Return from a shell function or sourced script.

## Synopsis

```sh
return [n]
```

## Description

`return` stops execution of the current shell function (or `.` script) and
returns status `n` (default `$?`).

## Options

Accepts no command-line options in the current build.

## Operands

Optional integer `n` sets the return status.

## Environment

Uses no custom environment variables.

## Input and Output

Produces no output.

## Exit Status

Returns status `n` to the caller.

## Examples

```sh
f() { return 0; }; f
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
