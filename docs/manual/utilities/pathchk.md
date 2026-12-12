# pathchk

Check pathname validity and portability.

## Synopsis

```sh
pathchk [-p] [-P] pathname...
```

## Description

`pathchk` checks each `pathname` operand for validity and portability. The
utility processes the operands in the order given on the command line. It
continues with the remaining operands after a failing operand. The asynchronous
events follow the default behavior.

Without options, `pathchk` checks each pathname against the underlying file
system. It writes a diagnostic for a pathname that exceeds `PATH_MAX` bytes. It
writes a diagnostic for a component longer than `NAME_MAX` bytes in its
containing directory. It writes a diagnostic for a component in a directory that
is not searchable. It writes a diagnostic for a byte sequence that is not valid
in its containing directory.

A pathname with missing components is not an error when a matching file can be
created without violating these checks. The utility uses `pathconf()` on the
longest existing directory prefix for the length limits, and it falls back to
`PATH_MAX` and `NAME_MAX`.

## Options

| Option | Behavior |
| --- | --- |
| `-p` | Check portable limits and characters instead of the file system |
| `-P` | Check for an empty pathname and components that start with a hyphen |
| `--` | End option processing. Arguments after `--` count as operands |

The `-p` option replaces the file system checks. It writes a diagnostic for a
pathname that exceeds `_POSIX_PATH_MAX` bytes. It writes a diagnostic for a
component longer than `_POSIX_NAME_MAX` bytes. It writes a diagnostic for a
character outside the portable filename character set. The portable filename
character set contains `A` through `Z`, `a` through `z`, `0` through `9`, `.`,
`_`, and `-`.

The `-P` option adds checks to the other options. It writes a diagnostic for an
empty pathname. It writes a diagnostic for a component whose first character is
a hyphen. The `-p` and `-P` options work alone and together in any order. An
unknown option or a missing operand writes the usage message `pathchk: usage:
pathchk [-p] [-P] pathname...` to `stderr`. The utility gives exit status `1`
for these errors.

## Operands

`pathname` names one or more pathnames to check.

## Environment

`pathchk` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`,
and `LC_MESSAGES`. `pathchk` defines no message catalogs.

## Input and Output

`pathchk` reads no `stdin` data and writes no output files. It produces no
`stdout` output. The standard error carries diagnostic messages only.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | Every pathname passed all checks |
| `>0` | An error occurred |

## Examples

```sh
pathchk '/tmp/my file.txt'
pathchk -p /tmp/valid_name.txt
pathchk -P /tmp/-bad
pathchk -pP /tmp/valid_name.txt
```

## See Also

- [basename](basename.md)
- [dirname](dirname.md)
- [Utilities Reference](index.md)
