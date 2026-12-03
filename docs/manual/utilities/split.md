# split

Split a file into fixed-size pieces.

## Synopsis

```sh
split [-a suffix_len] [-l line_count | -b bytes] [file [prefix]]
```

## Description

`split` divides an input file into sequential output files of fixed line count
(default `1000` lines) or fixed byte size.

## Options

- `-a suffix_len`: Use `suffix_len` alphabetic characters for suffixes (default
  `2`).
- `-b bytes`: Split into pieces of `bytes` size (supports `k` and `m` suffixes).
- `-l line_count`: Split into pieces of `line_count` lines.

## Operands

`file` is the input path (default `stdin`). `prefix` sets the output name prefix
(default `x`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Creates numbered output files and writes errors to `stderr`.

## Exit Status

`0` on success. Non-zero on invalid options or I/O errors.

## Examples

```sh
split -l 100 /tmp/log.txt /tmp/chunk_
```

## See Also

- [csplit](csplit.md)
- [cat](cat.md)
- [Utilities Reference](index.md)
