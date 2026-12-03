# find

Search directory hierarchies using predicate expressions.

## Synopsis

```sh
find [-H | -L] [path...] [expression]
```

## Description

`find` walks directory trees from each starting `path` and evaluates predicates
such as `-name`, `-type`, `-size`, `-mtime`, `-maxdepth`, `-print`, and `-exec`.

## Options

| Option | Behavior |
| --- | --- |
| `-H` | Follow symbolic links only on command-line paths |
| `-L` | Follow all symbolic links during traversal |

## Operands

`path` lists starting directories (defaults to `.`). `expression` specifies
search tests and actions.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes matched paths to `stdout` (default `-print`) and traversal errors to
`stderr`.

## Exit Status

`0` if all paths were traversed cleanly. Non-zero on errors.

## Examples

```sh
find /boot -name '*.so*'
find /tmp -type f -exec ls -l {} ';'
```

## See Also

- [xargs](xargs.md)
- [ls](ls.md)
- [Utilities Reference](index.md)
