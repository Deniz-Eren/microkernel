# ln

Create hard links or symbolic links between files.

## Synopsis

```sh
ln [-f] [-s] [-L | -P] source target
ln [-f] [-s] [-L | -P] source... directory
```

## Description

`ln` creates hard links (default) or symbolic links (`-s`) pointing to existing
files or paths.

## Options

| Option | Behavior |
| --- | --- |
| `-f` | Remove existing destination files before creating links |
| `-s` | Create symbolic links instead of hard links |
| `-L` | Dereference symbolic link targets when making hard links |
| `-P` | Link directly to symbolic links without dereferencing |

## Operands

`source` gives the link target. `target` or `directory` gives the new link path.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Produces no `stdout` output on success. Writes errors to `stderr`.

## Exit Status

`0` on success. Non-zero if link creation fails.

## Examples

```sh
ln -s /boot/sh /tmp/mysh
ln -f /tmp/a.txt /tmp/b.txt
```

## See Also

- [readlink](readlink.md)
- [realpath](realpath.md)
- [Utilities Reference](index.md)
