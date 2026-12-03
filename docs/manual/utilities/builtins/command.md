# command

Shell regular built-in command. Run a command bypassing shell functions or
describe a command.

## Synopsis

```sh
command [-p] [-v | -V] command_name [argument...]
```

## Description

`command` executes `command_name` without shell function lookup, or identifies
how `sh` resolves `command_name` (`-v` / `-V`).

## Options

| Option | Behavior |
| --- | --- |
| `-p` | Search using the default system `PATH` (`/boot:/bin`) |
| `-v` | Print the path or name used to invoke `command_name` |
| `-V` | Print a human-readable description of `command_name` |

## Operands

`command_name` and optional `argument` tokens specify the target command.

## Environment

Uses `PATH` unless `-p` selects the default search path.

## Input and Output

Writes resolution details to `stdout` for `-v` and `-V`.

## Exit Status

Returns `0` when found (`-v`/`-V`), the command status when executed, or `127`
when not found.

## Examples

```sh
command -v ls
command -p echo hello
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
