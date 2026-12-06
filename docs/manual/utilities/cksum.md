# cksum

Calculate CRC-32 checksums and byte counts.

## Synopsis

```sh
cksum [file...]
```

## Description

`cksum` computes a 32-bit cyclic redundancy check (CRC) and an octet count for
each input file and writes one result line to `stdout`. The CRC uses the
generating polynomial from the ISO/IEC 8802-3 Ethernet frame check sequence and
includes the file length in the calculation. Each line uses the `"%u %d %s\n"`
format with the checksum, the octet count, and the pathname. `cksum` omits the
pathname and its leading space when it reads `stdin` without file operands. The
asynchronous events follow the default behavior.

## Options

The `cksum` utility defines no options. It accepts the `--` operand to end
option processing.

| Option | Behavior |
| --- | --- |
| `--` | End option processing |

## Operands

`file` names each input path. A `-` operand selects `stdin` and prints `-` as
the pathname. Names that begin with `-` work as operands after `--`.

## Environment

`cksum` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`, and
`LC_MESSAGES` for `stderr` diagnostics. It defines no message catalogs.

## Input and Output

`cksum` reads each input file, plus `stdin` for a `-` operand or when no file
operand appears. It writes no output files. `stdout` carries one `"%u %d %s\n"`
line per file with the checksum, the octet count, and the pathname. `stderr`
carries the `perror()` diagnostic for files that cannot be opened or read.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | All files were processed successfully |
| `>0` | An input error or a `stdout` write error occurred |

## Examples

```sh
cksum /boot/sh
printf '123456789' | cksum
```

The first example prints the checksum, the octet count, and the pathname. The
second example reads `stdin` and prints the checksum and octet count only.

## See Also

- [cmp](cmp.md)
- [wc](wc.md)
- [Utilities Reference](index.md)
