# df

Report total, used, and available space on mounted filesystems.

## Synopsis

```sh
df [-k] [-P] [file...]
```

## Description

`df` queries filesystem statistics with `statvfs()` and prints one formatted row
for each filesystem. Each row shows the filesystem type (`bootfs`, `ext2`, or
`tmpfs`), total blocks, used blocks, available blocks, usage percentage, and
mount path.

## Options

| Option | Behavior |
| --- | --- |
| `-k` | Report sizes in 1024-byte blocks instead of 512-byte blocks |
| `-P` | Write output in standard portable column format |

## Operands

- `file`: One or more paths to query. When no operands are given, `df` reports
  all active mounts among `/`, `/boot`, `/tmp`, and `/mnt`.

## Environment

`df` uses no custom environment variables.

## Input and Output

Writes a column header line (`Filesystem`, `512-blocks` or `1024-blocks`,
`Used`, `Available`, `Cap`, `Mounted on`) followed by one line per mount point
to `stdout`. Errors write to `stderr`.

## Exit Status

- `0`: All requested filesystems were reported successfully.
- `1`: An invalid option was supplied or `statvfs()` failed for an operand.

## Examples

```sh
df
df -k /mnt
df -P -k / /tmp
```

## See Also

- [Boot Archive and Persistent Storage](../administration/boot-and-storage.md)
- [Utilities Reference](index.md)
