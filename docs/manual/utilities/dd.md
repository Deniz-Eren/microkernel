# dd

Convert and copy a file using block-oriented operands.

## Synopsis

```sh
dd [operand...]
```

## Description

`dd` copies data from an input file to an output file with configurable block
sizes, offsets, block counts, and case or newline conversions.

## Options

Accepts no command-line options in the current build.

## Operands

Accepts `if=file`, `of=file`, `ibs=n`, `obs=n`, `bs=n`, `count=n`, `skip=n`,
`seek=n`, and `conv=flags` (`lcase`, `ucase`, `notrunc`, `sync`, `noerror`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Copies bytes between `if=` (default `stdin`) and `of=` (default `stdout`).
Writes transfer statistics to `stderr`.

## Exit Status

`0` on success. Non-zero on bad operands or I/O errors.

## Examples

```sh
dd if=/tmp/in.bin of=/tmp/out.bin bs=512 count=4
```

## See Also

- [cp](cp.md)
- [cat](cat.md)
- [Utilities Reference](index.md)
