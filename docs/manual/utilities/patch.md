# patch

Apply a diff file to an original file.

## Synopsis

```sh
patch [-b] [-c | -e | -n | -u] [-C] [-d dir] [-i patchfile] [-l] [-N] \
  [-o outfile] [-p num] [-r rejfile] [-R] [file]
```

## Description

`patch` parses unified, context, or normal diff hunks and applies edits to
target source files.

## Options

| Option | Behavior |
| --- | --- |
| `-b` | Save a backup copy of each modified file |
| `-c` | Interpret patch as a context diff |
| `-C` | Check whether hunks apply without modifying files |
| `-d dir` | Change working directory to `dir` first |
| `-e` | Interpret patch as an `ed` script |
| `-i patchfile` | Read patch from `patchfile` instead of `stdin` |
| `-l` | Match whitespace loosely |
| `-n` | Interpret patch as a normal diff |
| `-N` | Ignore patches that appear already applied |
| `-o outfile` | Write patched output to `outfile` |
| `-p num` | Strip `num` leading path components from filenames |
| `-r rejfile` | Write rejected hunks to `rejfile` |
| `-R` | Reverse the patch |
| `-u` | Interpret patch as a unified diff |

## Operands

Optional `file` names the target file to patch.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Reads hunks from `-i patchfile` or `stdin`. Writes progress to `stdout` and
errors to `stderr`.

## Exit Status

`0` if all hunks applied. `1` if any hunk failed. `>1` on fatal errors.

## Examples

```sh
patch -p1 -i /tmp/fix.diff
```

## See Also

- [diff](diff.md)
- [ed](ed.md)
- [Utilities Reference](index.md)
