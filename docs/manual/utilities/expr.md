# expr

Evaluate arithmetic, comparison, and regex expressions.

## Synopsis

```sh
expr [--] expression...
```

## Description

`expr` evaluates integer arithmetic (`+`, `-`, `*`, `/`, `%`), comparison
operators, logical `|` and `&`, and anchored regular expression matching (`:`).

## Options

| Option | Behavior |
| --- | --- |
| `--` | End option processing |

## Operands

`expression` tokens form the expression to evaluate.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes the evaluated string or integer result to `stdout`.

## Exit Status

`0` if result is non-null and non-zero. `1` if result is empty or `0`. `>=2` on
syntax or division errors.

## Examples

```sh
expr 6 '*' 7
expr abcdef : 'abc\(.*\)'
```

## See Also

- [bc](bc.md)
- [test](test.md)
- [Utilities Reference](index.md)
