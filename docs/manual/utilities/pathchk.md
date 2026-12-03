# pathchk

Validate pathnames for portability.

## Synopsis

```sh
pathchk [-p] [-P] pathname...
```

## Description

`pathchk` checks each pathname against length limits (`PATH_MAX`, `NAME_MAX`),
portable character sets (`-p`), and leading hyphens or empty paths (`-P`).

## Options

| Option | Behavior |
| --- | --- |
| `-p` | Check against strict POSIX portable filename characters and limits |
| `-P` | Check for empty pathnames and components starting with `-` |

## Operands

`pathname` lists one or more pathnames to check.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Produces no `stdout` output on valid paths. Writes diagnostics to `stderr`.

## Exit Status

`0` if all pathnames pass. Non-zero if any check fails.

## Examples

```sh
pathchk -p /tmp/valid_name.txt
```

## See Also

- [basename](basename.md)
- [dirname](dirname.md)
- [Utilities Reference](index.md)
