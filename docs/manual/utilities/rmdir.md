# rmdir

Remove empty directories.

## Synopsis

```sh
rmdir [-p] directory...
```

## Description

`rmdir` removes empty directory entries. With `-p`, it also removes newly empty
parent directories along the path.

## Options

| Option | Behavior |
| --- | --- |
| `-p` | Remove empty parent directory components after removing the target |

## Operands

`directory` lists one or more empty directory paths.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Produces no `stdout` output on success. Writes errors to `stderr`.

## Exit Status

`0` on success. Non-zero if a directory is non-empty or cannot be removed.

## Examples

```sh
rmdir -p /tmp/a/b/c
```

## See Also

- [mkdir](mkdir.md)
- [rm](rm.md)
- [Utilities Reference](index.md)
