# id

Display user and group identity information.

## Synopsis

```sh
id [-G | -g | -u] [-n] [-r] [user]
```

## Description

`id` prints the active real and effective user IDs, group IDs, and supplementary
group list for the calling process.

## Options

| Option | Behavior |
| --- | --- |
| `-G` | Print all supplementary and primary group IDs |
| `-g` | Print only the effective group ID |
| `-n` | Print user or group names instead of numeric IDs |
| `-r` | Print the real ID instead of the effective ID |
| `-u` | Print only the effective user ID |

## Operands

Optional `user` selects a named user when supported by NSS lookup.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes identity fields to `stdout` and errors to `stderr`.

## Exit Status

`0` on success. Non-zero on invalid options or lookup errors.

## Examples

```sh
id
id -un
```

## See Also

- [logname](logname.md)
- [getent](getent.md)
- [Utilities Reference](index.md)
