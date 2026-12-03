# renice

Adjust nice priorities of running processes.

## Synopsis

```sh
renice -n increment [-g | -p | -u] id...
```

## Description

`renice` changes the nice priority value (`-20..19`) of active processes by PID
(`-p`), process group (`-g`), or user (`-u`).

## Options

| Option | Behavior |
| --- | --- |
| `-n increment` | Add signed `increment` to the target nice value |
| `-g` | Interpret IDs as process group IDs |
| `-p` | Interpret IDs as process IDs (default) |
| `-u` | Interpret IDs as user IDs |

## Operands

`id` lists one or more numeric target identifiers.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Produces no `stdout` output on success. Writes error diagnostics to `stderr`.

## Exit Status

`0` on success. Non-zero if any target update fails.

## Examples

```sh
renice -n 5 -p 12
```

## See Also

- [nice](nice.md)
- [ps](ps.md)
- [Utilities Reference](index.md)
