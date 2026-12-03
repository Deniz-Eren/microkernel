# realpath

Resolve a pathname to its canonical absolute path.

## Synopsis

```sh
realpath [-e | -E] path...
```

## Description

`realpath` resolves `.`, `..`, and symbolic links for each `path` and prints the
canonical absolute pathname.

## Options

| Option | Behavior |
| --- | --- |
| `-e` | Require all path components to exist |
| `-E` | Allow the final component not to exist |

## Operands

`path` lists one or more pathnames to resolve.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes one canonical pathname per line to `stdout`.

## Exit Status

`0` on success. Non-zero if resolution fails.

## Examples

```sh
realpath /usr/bin/ldd
realpath /bin/sh
```

## See Also

- [readlink](readlink.md)
- [dirname](dirname.md)
- [Utilities Reference](index.md)
