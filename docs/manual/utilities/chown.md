# chown

Change file owner and optional group.

## Synopsis

```sh
chown [-R] [-h] [-H | -L | -P] owner[:group] file...
```

## Description

`chown` updates the user ID (and optionally the group ID) of each specified
file.

## Options

| Option | Behavior |
| --- | --- |
| `-R` | Recurse into directories |
| `-h` | Change symbolic links instead of their targets |
| `-H` | Follow command-line symbolic links during `-R` |
| `-L` | Follow all symbolic links during `-R` |
| `-P` | Do not follow symbolic links during `-R` |

## Operands

`owner[:group]` sets the target user and optional group. `file` lists one or
more paths.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Produces no `stdout` output on success. Writes error messages to `stderr`.

## Exit Status

`0` on success. Non-zero on invalid owner or ownership errors.

## Examples

```sh
chown 0:0 /tmp/data.txt
chown -R 0 /tmp/work
```

## See Also

- [chgrp](chgrp.md)
- [chmod](chmod.md)
- [Utilities Reference](index.md)
