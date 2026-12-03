# ps

Report active process status.

## Synopsis

```sh
ps [-A | -e] [-a] [-d] [-f] [-l] [-p pidlist] [-g pgidlist] [-o format]
```

## Description

`ps` queries the kernel process snapshot (`ProcList()`) and prints process IDs,
parent IDs, priorities, states, CPU ticks, and command names.

## Options

| Option | Behavior |
| --- | --- |
| `-A / -e` | Select all processes |
| `-a` | Select processes with terminals except session leaders |
| `-d` | Select all processes except session leaders |
| `-f` | Print full-format columns |
| `-l` | Print long-format columns |
| `-p pidlist` | Select specific PIDs |
| `-g pgidlist` | Select processes in specified process groups |
| `-o format` | Display custom comma-separated output columns |

## Operands

`ps` takes no positional file operands.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes tabular process rows to `stdout` and errors to `stderr`.

## Exit Status

`0` on success. Non-zero on invalid options or empty selection.

## Examples

```sh
ps -ef
ps -o pid,ppid,comm
```

## See Also

- [nice](nice.md)
- [renice](renice.md)
- [Utilities Reference](index.md)
