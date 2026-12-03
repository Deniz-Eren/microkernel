# cksum

Calculate CRC-32 checksums and byte counts.

## Synopsis

```sh
cksum [--] [file...]
```

## Description

`cksum` computes the POSIX 32-bit cyclic redundancy check (CRC-32) and total
octet count for each file or `stdin`.

## Options

| Option | Behavior |
| --- | --- |
| `--` | End option processing |

## Operands

`file` lists optional files to hash (defaults to `stdin`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes `<crc> <bytes> [file]` lines to `stdout` and errors to `stderr`.

## Exit Status

`0` on success. Non-zero if an input file cannot be opened or read.

## Examples

```sh
cksum /boot/sh
echo hello | cksum
```

## See Also

- [cmp](cmp.md)
- [wc](wc.md)
- [Utilities Reference](index.md)
