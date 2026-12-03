# chgrp

Change the group ownership of files.

## Synopsis

```sh
chgrp [-R] [-h] [-H | -L | -P] group file...
```

## Description

`chgrp` updates the group ID of each target file using numeric GIDs or group
names.

## Options

| Option | Behavior |
| --- | --- |
| `-R` | Recurse into directories |
| `-h` | Change symbolic links instead of their targets |
| `-H` | Follow command-line symbolic links during `-R` |
| `-L` | Follow all symbolic links during `-R` |
| `-P` | Do not follow symbolic links during `-R` |

## Operands

`group` gives the target group name or numeric GID. `file` lists one or more
paths.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Produces no `stdout` output on success. Writes error messages to `stderr`.

## Exit Status

`0` on success. Non-zero if group lookup or ownership change fails.

## Examples

```sh
chgrp 0 /tmp/testfile
chgrp -R 0 /tmp/dir
```

## See Also

- [chown](chown.md)
- [chmod](chmod.md)
- [Utilities Reference](index.md)
