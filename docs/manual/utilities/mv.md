# mv

Move or rename files and directories.

## Synopsis

```sh
mv [-f] source... target
```

## Description

`mv` renames or moves files and directories using `rename()` (with
cross-directory target handling).

## Options

| Option | Behavior |
| --- | --- |
| `-f` | Overwrite destination files without prompting |

## Operands

`source` lists one or more paths to move. `target` is the new path or
destination directory.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Produces no `stdout` output on success. Writes errors to `stderr`.

## Exit Status

`0` on success. Non-zero if any move fails.

## Examples

```sh
mv /tmp/old.txt /tmp/new.txt
```

## See Also

- [cp](cp.md)
- [rm](rm.md)
- [Utilities Reference](index.md)
