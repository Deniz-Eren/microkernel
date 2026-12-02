# sh

Command language interpreter for `microkernel`.

## Synopsis

```sh
sh [-e] [-f] [-u] [-s] [command_file [argument...]]
sh [-e] [-f] [-u] -c command_string [command_name [argument...]]
```

## Description

`sh` reads commands from a command string (`-c`), a script file, or `stdin`,
expands shell syntax, and executes built-in commands or external Ring 3
utilities. When `stdin` is a terminal and no script is given, `sh` starts an
interactive session with the `$ ` prompt and job control.

## Options

| Option | Behavior |
| --- | --- |
| `-c command_string` | Execute `command_string` and exit |
| `-e` | Exit immediately if an unchecked command returns non-zero |
| `-f` | Disable pathname expansion (globbing) |
| `-u` | Treat unset variables as an error during expansion |
| `-s` | Read commands from `stdin` |
| `--` | Stop option processing and treat remaining arguments as operands |

## Operands

- `command_file`: Path to a shell script to execute.
- `command_name`: Value assigned to `$0` when `-c` is active.
- `argument`: Positional parameters assigned to `$1`, `$2`, and so on.

## Environment

- `PATH`: Colon-separated command search path (defaults to `/boot:/bin`).
- `OPTIND`: Initialized to `1` at shell startup for `getopts`.

## Input and Output

Interactive sessions read lines from `/dev/tty` (`stdin`) and print the `$ `
prompt to `stdout`. Non-interactive invocations read scripts to EOF and write
diagnostics to `stderr`.

## Exit Status

- Returns the exit status of the last executed command (or `exit` argument).
- Returns `2` on invalid `-c` invocation without a command string.
- Returns `127` if `command_file` cannot be opened.

## Examples

```sh
sh -c 'echo "hello from $0"' demo
sh -e /tmp/script.sh arg1 arg2
```

## See Also

- [Shell Built-In Commands](builtins/index.md)
- [First Boot and Shell Usage](../getting-started/first-boot.md)
