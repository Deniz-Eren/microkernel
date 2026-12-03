# test

Evaluate conditional file, string, and integer expressions.

## Synopsis

```sh
test [expression]
[ [expression] ]
```

## Description

`test` evaluates file predicates (`-e`, `-f`, `-d`, `-r`, `-w`, `-x`, `-s`,
`-L`), string tests (`-z`, `-n`, `=`, `!=`), integer comparisons (`-eq`, `-ne`,
`-lt`, `-le`, `-gt`, `-ge`), and boolean operators (`!`, `-a`, `-o`).

## Options

Accepts no command-line options in the current build.

## Operands

`expression` tokens form the condition to test. When invoked as `[`, the final
operand must be `]`.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Produces no `stdout` output. Writes syntax errors to `stderr`.

## Exit Status

`0` if expression evaluates true. `1` if false. `>1` on syntax errors.

## Examples

```sh
test -f /boot/sh && echo ok
[ 3 -lt 5 ]
```

## See Also

- [expr](expr.md)
- [sh](sh.md)
- [Utilities Reference](index.md)
