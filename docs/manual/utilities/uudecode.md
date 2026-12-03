# uudecode

Decode a file encoded by `uuencode`.

## Synopsis

```sh
uudecode [-o outfile] [file]
```

## Description

`uudecode` decodes historical `begin` or Base64 (`begin-base64`) text streams
produced by `uuencode` back into binary output.

## Options

- `-o outfile`: Write decoded output to `outfile` instead of the header
  filename.

## Operands

Optional `file` names the encoded input (defaults to `stdin`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Reads encoded text from `file` or `stdin` and writes decoded bytes to the
destination file.

## Exit Status

`0` on success. Non-zero on malformed headers or I/O errors.

## Examples

```sh
uudecode -o /tmp/out.bin /tmp/in.uue
```

## See Also

- [uuencode](uuencode.md)
- [cksum](cksum.md)
- [Utilities Reference](index.md)
