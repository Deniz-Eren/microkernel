# realpath

Resolve a pathname to its canonical absolute path.

## Synopsis

```sh
realpath [-E|-e] file
```

## Description

`realpath` canonicalizes the pathname `file` and writes the canonical absolute
pathname followed by one newline to `stdout`. The canonical form removes `.`,
`..`, duplicate slashes, and symbolic links. The asynchronous events follow the
default behavior. If canonicalization fails, `realpath` writes nothing to
`stdout`, writes a diagnostic to `stderr`, and gives a non-zero exit status.

## Options

| Option | Behavior |
| --- | --- |
| `-E` | Allow the final component not to exist |
| `-e` | Require every component, including the final one, to exist |
| `--` | End option processing. Every argument after `--` counts as an operand |

The default mode behaves like `-E`. Specifying both options is not an error. The
last option given determines the behavior, so `-eE` acts like `-E` and `-Ee`
acts like `-e`. The `--` form supports an operand that starts with a hyphen, for
example `realpath -- -file`. An unknown option, a missing operand, or an extra
operand writes `realpath: usage: realpath [-E|-e] file` to `stderr` and gives
exit status `1`.

With `-E`, a missing final component expands the final symbolic links. The
parent directory of the expanded pathname must exist and be a directory.
Trailing slash characters on a missing final component are ignored and never
appear in the output, so `realpath -E /tmp/nofile/` prints `/tmp/nofile`. A
trailing slash on an existing non-directory fails with exit status `1`. A
missing intermediate component, a non-directory parent, an unresolved expanded
prefix, and a symbolic link loop fail with exit status `1`. With `-e`, every
component must exist, and a dangling symbolic link fails.

## Operands

`file` is exactly one pathname to canonicalize.

## Environment

`realpath` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`,
and `LC_MESSAGES`. `realpath` defines no message catalogs.

## Input and Output

`realpath` reads no `stdin` data and writes no output files. It writes the
canonical pathname to `stdout`. A `stdout` write error writes a `stdout`
diagnostic to `stderr`.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | The canonical pathname printed successfully |
| `1` | An option, operand, resolution, or `stdout` error occurred |

## Examples

```sh
realpath /usr/bin/ldd
realpath -e /bin/sh
realpath -E /tmp/does-not-exist-yet
```

## See Also

- [readlink](readlink.md)
- [dirname](dirname.md)
- [Utilities Reference](index.md)
