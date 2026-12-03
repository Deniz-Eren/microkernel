# newgrp

Switch the active group identity and start a shell.

## Synopsis

```sh
newgrp [-l] [group]
```

## Description

`newgrp` changes the effective group ID to `group` (or the default primary
group) and executes the user shell.

## Options

| Option | Behavior |
| --- | --- |
| `-l` | Reinitialize environment as a login shell |

## Operands

Optional `group` names the target group or numeric GID.

## Environment

`SHELL` selects the shell binary to execute (defaults to `/boot/sh`).

## Input and Output

Replaces the current process with the shell on success. Writes errors to
`stderr`.

## Exit Status

Does not return on success. Returns non-zero if group lookup or `exec` fails.

## Examples

```sh
newgrp 0
```

## See Also

- [id](id.md)
- [sh](sh.md)
- [Utilities Reference](index.md)
