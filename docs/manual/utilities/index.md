# Utilities Reference

This section documents the Ring 3 command-line utilities and shell built-in
commands of `microkernel`. Utilities target interfaces from POSIX.1-2024 (IEEE
Std 1003.1-2024).

```{note}
POSIX® is a registered trademark of the Institute of Electrical and Electronic
Engineers, Inc. Command pages use original descriptions and make no claim of
official certification.
```

## Standard Conventions

- **Exit status:** `0` indicates success. Non-zero values indicate an error or
  specific command condition.
- **Options:** Commands follow standard single-letter option parsing (`getopt`)
  and accept `--` to end option processing.
- **Output streams:** Normal output writes to `stdout` (fd `1`). Diagnostics
  write to `stderr` (fd `2`).

## Reference Page Template

Every new utility page in `docs/manual/utilities/<name>.md` (or
`docs/manual/utilities/builtins/<name>.md` for shell built-ins) must use these
sections in order:

1. `## Synopsis`
2. `## Description`
3. `## Options`
4. `## Operands`
5. `## Environment`
6. `## Input and Output`
7. `## Exit Status`
8. `## Examples`
9. `## See Also`

## Available Command Pages

- [Shell Built-In Commands](builtins/index.md): Special and regular built-in
  commands executed directly inside `sh`.
- [df](df.md): Report free and used filesystem space.
- [ldd](ldd.md): Print shared library dependencies of an ELF binary.
- [sh](sh.md): POSIX-targeted Ring 3 command language interpreter.

```{toctree}
:maxdepth: 2

builtins/index
df
ldd
sh
```
