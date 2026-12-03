# mkdir

Create directories.

## Synopsis

```sh
mkdir [-p] [-m mode] directory...
```

## Description

`mkdir` creates each specified directory, optionally creating missing parent
directories (`-p`) and applying permissions (`-m`).

## Options

| Option | Behavior |
| --- | --- |
| `-m mode` | Set octal permission mode on newly created directories |
| `-p` | Create missing parent directories and ignore existing targets |

## Operands

`directory` lists one or more directory paths to create.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Produces no `stdout` output on success. Writes error messages to `stderr`.

## Exit Status

`0` on success. Non-zero if any directory cannot be created.

## Examples

```sh
mkdir -p /tmp/a/b/c
mkdir -m 0700 /tmp/private
```

## See Also

- [rmdir](rmdir.md)
- [rm](rm.md)
- [Utilities Reference](index.md)
