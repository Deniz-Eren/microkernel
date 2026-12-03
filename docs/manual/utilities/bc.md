# bc

Arbitrary-precision arithmetic calculator.

## Synopsis

```sh
bc [-l] [file...]
```

## Description

`bc` evaluates arbitrary-precision decimal arithmetic expressions, variables,
control loops, and user functions from files or `stdin`.

## Options

- `-l`: Load the standard math library (`s`, `c`, `e`, `l`, `a`) and set
  `scale=20`.

## Operands

`file` lists optional input files executed before reading `stdin`.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Reads statements from input files and `stdin`. Writes computed results to
`stdout` and errors to `stderr`.

## Exit Status

`0` on success. Non-zero on syntax or runtime errors.

## Examples

```sh
echo '2^32' | bc
echo 'scale=4; 22/7' | bc -l
```

## See Also

- [expr](expr.md)
- [awk](awk.md)
- [Utilities Reference](index.md)
