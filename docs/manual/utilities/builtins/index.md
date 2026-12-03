# Shell Built-In Commands

Built-in commands run directly inside the `sh` process without spawning a child
executable. They control shell variables, job control, working directories,
traps, and execution flow. `sh` also provides built-in fast paths for
[echo](../echo.md), [false](../false.md), and [true](../true.md).

## Available Built-In Pages

- [alias](alias.md): Define or display command aliases.
- [break](break.md): Exit from enclosing `for`, `while`, or `until` loops.
- [cd](cd.md): Change the shell current working directory.
- [:](colon.md): Evaluate arguments for side effects and return zero.
- [command](command.md): Run a command bypassing shell functions or describe a
  command.
- [continue](continue.md): Skip to the next iteration of an enclosing loop.
- [.](dot.md): Read and execute commands from a file in the current shell.
- [eval](eval.md): Concatenate arguments and execute them as a shell command.
- [exec](exec.md): Replace the shell image with another command or apply
  redirections.
- [exit](exit.md): Terminate the current shell process.
- [export](export.md): Mark shell variables for export to child processes.
- [getopts](getopts.md): Parse positional option arguments inside shell scripts.
- [hash](hash.md): Display or clear the shell command path cache.
- [pwd](pwd.md): Print the current working directory pathname.
- [read](read.md): Read a line from standard input into shell variables.
- [readonly](readonly.md): Mark shell variables as read-only.
- [return](return.md): Return from a shell function or sourced script.
- [set](set.md): Set or unset shell options and positional parameters.
- [shift](shift.md): Shift positional parameters down by `n` positions.
- [times](times.md): Display accumulated shell and child CPU times.
- [trap](trap.md): Register or display signal and exit handlers.
- [ulimit](ulimit.md): Display or set process resource limits.
- [umask](umask.md): Display or set the file mode creation mask.
- [unalias](unalias.md): Remove alias definitions from the active shell.
- [unset](unset.md): Unset shell variables or functions.
- [wait](wait.md): Wait for background child processes to complete.

```{toctree}
:maxdepth: 1
:titlesonly:
:hidden:

alias
break
cd
colon
command
continue
dot
eval
exec
exit
export
getopts
hash
pwd
read
readonly
return
set
shift
times
trap
ulimit
umask
unalias
unset
wait
```

## See Also

- [sh](../sh.md)
- [Utilities Reference](../index.md)
