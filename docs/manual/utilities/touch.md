# touch

Create empty files or update file timestamps.

## Synopsis

```sh
touch [-a] [-c] [-m] file...
```

## Description

`touch` updates access and modification timestamps on each file and creates
missing files unless `-c` is set.

## Options

| Option | Behavior |
| --- | --- |
| `-a` | Update only the access time |
| `-c` | Do not create missing files |
| `-m` | Update only the modification time |

## Operands

`file` lists one or more target paths.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Produces no `stdout` output on success. Writes errors to `stderr`.

## Exit Status

`0` on success. Non-zero if creating or updating any file fails.

## Examples

```sh
touch /tmp/stamp.txt
touch -c /tmp/existing.txt
```

## See Also

- [ls](ls.md)
- [rm](rm.md)
- [Utilities Reference](index.md)
