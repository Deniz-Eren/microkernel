# cp

Copy files and directories.

## Synopsis

```sh
cp [-r | -R] source... target
```

## Description

`cp` copies one or more source files to a destination file or directory. With
`-r` or `-R`, `cp` copies directory trees recursively.

## Options

| Option | Behavior |
| --- | --- |
| `-r` | Copy directories recursively |
| `-R` | Copy directories recursively |

## Operands

`source` lists one or more input paths. `target` is the destination path or
directory.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Produces no `stdout` output on success. Writes error diagnostics to `stderr`.

## Exit Status

`0` on success. Non-zero if any copy operation fails.

## Examples

```sh
cp /etc/ld.so.conf /tmp/ld.so.conf
cp -R /tmp/src /tmp/dst
```

## See Also

- [mv](mv.md)
- [rm](rm.md)
- [Utilities Reference](index.md)
