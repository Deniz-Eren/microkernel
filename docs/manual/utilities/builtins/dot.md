# .

Shell special built-in command. Read and execute commands from a file in the
current shell.

## Synopsis

```sh
. file
. -- file
```

## Description

`.` (dot) reads commands from `file` and runs them in the active `sh`
environment. Variable assignments and function definitions persist after the
utility finishes. A `return` command ends the sourced file and sets the exit
status.

A missing operand, extra operands, a file that the shell cannot find, or a parse
error in the file is a special built-in utility error. A non-interactive `sh`
aborts on this error. An interactive `sh` writes a diagnostic to `stderr` and
continues with a non-zero status. The `command` built-in suppresses the abort
for a dot run through it.

## Options

The `.` utility supports no options. A first `--` argument marks the end of
options and the shell discards it.

## Operands

`file` names the script file to source. The shell finds `file` through `PATH`
when `file` contains no slash character. The shell must find a readable file,
and the file does not need to be executable. The search skips unreadable
results. An explicitly empty `PATH` performs no search.

## Environment

`PATH` provides the search path for `file` when the operand holds no slash. With
`set -a`, the shell exports each assignment that the sourced file makes.

## Input and Output

The sourced commands read `stdin` and write `stdout` and `stderr` of the active
shell. Redirections inside `file` apply to the sourced commands.

## Exit Status

Returns the exit status of the last command in `file`. An empty `file` gives
status `0`. Returns `2` for a missing operand, extra operands, or a parse error,
and `1` when `file` cannot be found or opened.

## Examples

```sh
. /tmp/env.sh
echo $DOT_VAL
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
