# readlink

Display the target of a symbolic link.

## Synopsis

```sh
readlink [-n] file
```

## Description

`readlink` reads the target string stored in a symbolic link and writes it to
`stdout`.

## Options

| Option | Behavior |
| --- | --- |
| `-n` | Suppress the trailing newline |

## Operands

`file` is the symbolic link path to inspect.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes the link target to `stdout` and errors to `stderr`.

## Exit Status

`0` on success. Non-zero if `file` is not a symbolic link or cannot be read.

## Examples

```sh
readlink /bin
readlink /usr/bin/ldd
```

## See Also

- [realpath](realpath.md)
- [ln](ln.md)
- [Utilities Reference](index.md)
