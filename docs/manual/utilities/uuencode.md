# uuencode

Encode a binary file into printable ASCII text.

## Synopsis

```sh
uuencode [-m] [file] decode_pathname
```

## Description

`uuencode` encodes binary bytes into historical `uuencode` format or Base64
(`-m`) with a `begin` header naming `decode_pathname`.

## Options

| Option | Behavior |
| --- | --- |
| `-m` | Encode using Base64 (`begin-base64`) instead of historical encoding |

## Operands

Optional `file` names the input (default `stdin`). `decode_pathname` is stored
in the output header.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes ASCII-encoded text to `stdout`.

## Exit Status

`0` on success. Non-zero on missing operands or I/O errors.

## Examples

```sh
uuencode -m /tmp/in.bin in.bin > /tmp/in.b64
```

## See Also

- [uudecode](uudecode.md)
- [cksum](cksum.md)
- [Utilities Reference](index.md)
