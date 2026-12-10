# true

Return a zero exit status.

## Synopsis

```sh
true
```

## Description

`true` performs no action and exits immediately with status `0`. The
asynchronous events follow the default behavior.

## Options

`true` accepts no command-line options.

## Operands

`true` ignores all arguments, including `--` and hyphenated words such as `-n`.

## Environment

`true` uses no environment variables.

## Input and Output

`true` does not read `stdin`, input files, or output files. It writes nothing to
`stdout` or `stderr`.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | `true` always exits with a zero status |

## Examples

```sh
true && echo ok
```

## See Also

- [false](false.md)
- [test](test.md)
- [Utilities Reference](index.md)
