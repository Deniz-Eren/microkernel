# diff

Compare files or directories and show line differences.

## Synopsis

```sh
diff [-b] [-c | -C n | -e | -q | -u | -U n] [-i] [-L label] [-N] [-r] [-w] \
  path1 path2
```

## Description

`diff` compares two text files (or directory trees with `-r`) and formats
line-by-line differences in normal, unified, context, or `ed` script form.

## Options

| Option | Behavior |
| --- | --- |
| `-b` | Ignore changes in whitespace runs |
| `-c` | Output 3 lines of copied context |
| `-C n` | Output `n` lines of copied context |
| `-e` | Output an `ed` script |
| `-i` | Ignore letter case differences |
| `-L label` | Override header label in unified or context diffs |
| `-N` | Treat missing files in directory diffs as empty |
| `-q` | Report only whether files differ |
| `-r` | Compare subdirectories recursively |
| `-u` | Output 3 lines of unified context |
| `-U n` | Output `n` lines of unified context |
| `-w` | Ignore all whitespace differences |

## Operands

`path1` and `path2` are the two files or directories to compare.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes formatted differences to `stdout` and errors to `stderr`.

## Exit Status

`0` if inputs match. `1` if differences exist. `>1` on errors.

## Examples

```sh
diff -u /tmp/old.txt /tmp/new.txt
diff -rq /tmp/dir1 /tmp/dir2
```

## See Also

- [patch](patch.md)
- [cmp](cmp.md)
- [Utilities Reference](index.md)
