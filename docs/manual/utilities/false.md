# false

Return a non-zero exit status.

## Synopsis

```sh
false
```

## Description

`false` performs no action and exits immediately with status `1`.

## Options

Accepts no command-line options in the current build.

## Operands

`false` ignores all arguments.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Produces no output.

## Exit Status

Always returns `1`.

## Examples

```sh
false || echo failed
```

## See Also

- [true](true.md)
- [test](test.md)
- [Utilities Reference](index.md)
