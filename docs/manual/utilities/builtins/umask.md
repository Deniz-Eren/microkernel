# umask

Shell regular built-in command. Display or set the file mode creation mask.

## Synopsis

```sh
umask [-S] [--] [mask]
```

## Description

`umask` prints the active file creation mask (octal or symbolic `-S`) or sets a
new octal or symbolic mask.

## Options

| Option | Behavior |
| --- | --- |
| `-S` | Print mask in symbolic `u=...,g=...,o=...` form |
| `--` | End option processing |

## Operands

Optional `mask` sets a new octal or symbolic creation mask.

## Environment

Uses no custom environment variables.

## Input and Output

Prints the active mask to `stdout` when `mask` is omitted.

## Exit Status

`0` on success. Non-zero on invalid mask syntax.

## Examples

```sh
umask
umask -S
umask 0022
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
