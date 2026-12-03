# du

Estimate file and directory space usage.

## Synopsis

```sh
du [-a | -s] [-k] [-x] [-H | -L] [file...]
```

## Description

`du` traverses files and directory trees and prints disk usage totals in
512-byte (default) or 1024-byte (`-k`) blocks.

## Options

| Option | Behavior |
| --- | --- |
| `-a` | Report counts for all files, not only directories |
| `-k` | Report block counts in 1024-byte units |
| `-s` | Display only one summary total per operand |
| `-x` | Stay within the starting filesystem |
| `-H` | Follow command-line symbolic links |
| `-L` | Follow all symbolic links |

## Operands

`file` lists files or directories to measure (defaults to `.`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes `<blocks> <path>` lines to `stdout` and diagnostics to `stderr`.

## Exit Status

`0` on success. Non-zero if any entry cannot be inspected.

## Examples

```sh
du -sk /tmp
du -ak /mnt
```

## See Also

- [df](df.md)
- [ls](ls.md)
- [Utilities Reference](index.md)
