# read

Shell regular built-in command. Read a line from standard input into shell
variables.

## Synopsis

```sh
read [-r] [-d delim] [--] [var...]
```

## Description

`read` reads one record from `stdin`, splits fields using `IFS`, and assigns
them to the named shell variables (default `REPLY`).

## Options

| Option | Behavior |
| --- | --- |
| `-d delim` | Stop reading at delimiter character `delim` instead of newline |
| `-r` | Treat backslashes literally instead of as line-escape characters |
| `--` | End option processing |

## Operands

`var` lists one or more shell variable names to receive split fields.

## Environment

Reads `IFS` for field splitting (defaults to space, tab, newline).

## Input and Output

Reads from `stdin` and produces no `stdout` output.

## Exit Status

`0` on success. Non-zero on EOF.

## Examples

```sh
printf 'alpha beta\n' | { read a b; echo "$b $a"; }
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
