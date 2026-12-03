# ls

List directory contents.

## Synopsis

```sh
ls [-a] [-l] [--] [file...]
```

## Description

`ls` lists directory entries or file metadata for each specified path (defaults
to the current directory).

## Options

| Option | Behavior |
| --- | --- |
| `-a` | Include entries whose names begin with `.` |
| `-l` | Display long format with mode, links, size, and name |
| `--` | End option processing |

## Operands

`file` lists files or directories to display (defaults to `.`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes sorted entry listings to `stdout` and errors to `stderr`.

## Exit Status

`0` on success. Non-zero if any operand cannot be accessed.

## Examples

```sh
ls /boot
ls -la /tmp
```

## See Also

- [find](find.md)
- [du](du.md)
- [Utilities Reference](index.md)
