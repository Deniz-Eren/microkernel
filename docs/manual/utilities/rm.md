# rm

Remove files and directories.

## Synopsis

```sh
rm [-f] [-r | -R] file...
```

## Description

`rm` unlinks files and, when `-r` or `-R` is given, removes directory
hierarchies recursively.

## Options

| Option | Behavior |
| --- | --- |
| `-f` | Ignore nonexistent files and suppress prompts |
| `-r` | Remove directories and their contents recursively |
| `-R` | Remove directories and their contents recursively |

## Operands

`file` lists one or more paths to remove.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Produces no `stdout` output on success. Writes error messages to `stderr`.

## Exit Status

`0` on success. Non-zero if removal fails (unless ignored by `-f`).

## Examples

```sh
rm -f /tmp/temp.txt
rm -rf /tmp/work
```

## See Also

- [rmdir](rmdir.md)
- [mv](mv.md)
- [Utilities Reference](index.md)
