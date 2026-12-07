# false

Return a non-zero exit status.

## Synopsis

```sh
false
```

## Description

`false` performs no action and exits immediately with status `1`. The
asynchronous events follow the default behavior.

## Options

`false` accepts no command-line options.

## Operands

`false` ignores all arguments.

## Environment

`false` uses no environment variables.

## Input and Output

`false` does not read `stdin`, input files, or output files. It writes nothing
to `stdout` or `stderr`.

## Exit Status

| Value | Meaning |
| --- | --- |
| `1` | `false` always exits with a non-zero status |

## Examples

```sh
false || echo failed
```

## See Also

- [true](true.md)
- [test](test.md)
- [Utilities Reference](index.md)
