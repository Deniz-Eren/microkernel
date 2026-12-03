# ulimit

Shell regular built-in command. Display or set process resource limits.

## Synopsis

```sh
ulimit [-H | -S] [-a | -c | -d | -f | -n | -s | -t | -v] [--] [limit]
```

## Description

`ulimit` reads or updates soft (`-S`) and hard (`-H`) resource limits through
`SYS_PROC_RLIMIT`.

## Options

| Option | Behavior |
| --- | --- |
| `-H` | Query or set hard limits |
| `-S` | Query or set soft limits |
| `-a` | Display all active resource limits |
| `-c` | Core file size limit |
| `-d` | Data segment size limit |
| `-f` | Maximum file size limit (default) |
| `-n` | Maximum open file descriptors |
| `-s` | Stack size limit |
| `-t` | CPU time limit in seconds |
| `-v` | Virtual memory limit |
| `--` | End option processing |

## Operands

Optional `limit` sets a numeric value or `unlimited`.

## Environment

Uses no custom environment variables.

## Input and Output

Prints limit values (or `unlimited`) to `stdout`.

## Exit Status

`0` on success. Non-zero on invalid options or permission errors.

## Examples

```sh
ulimit -a
ulimit -n
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
