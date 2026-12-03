# env

Set environment variables and run a command.

## Synopsis

```sh
env [-i] [--] [name=value...] [utility [argument...]]
```

## Description

`env` modifies the process environment and executes `utility`. When no utility
is given, `env` prints the active environment.

## Options

| Option | Behavior |
| --- | --- |
| `-i` | Start with an empty environment before applying assignments |
| `--` | End option processing |

## Operands

`name=value` sets environment variables. `utility` and `argument` name the
program to execute.

## Environment

Reads and updates the inherited process environment.

## Input and Output

Prints `NAME=VALUE` lines to `stdout` when no utility is specified.

## Exit Status

`0` when printing environment. `126` or `127` if `utility` fails to execute.

## Examples

```sh
env
env -i PATH=/boot:/bin sh -c 'echo $PATH'
```

## See Also

- [sh](sh.md)
- [nice](nice.md)
- [Utilities Reference](index.md)
