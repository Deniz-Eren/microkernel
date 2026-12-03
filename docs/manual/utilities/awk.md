# awk

Pattern scanning and text processing language.

## Synopsis

```sh
awk [-F sep] [-v var=val]... 'program' [file...]
awk [-F sep] [-v var=val]... -f progfile [file...]
```

## Description

`awk` scans each input line, splits it into fields, and executes pattern-action
rules. It supports variables, arrays, functions, and regular expressions.

## Options

| Option | Behavior |
| --- | --- |
| `-F sep` | Set the input field separator `FS` to `sep` |
| `-f progfile` | Read program source from `progfile` |
| `-v var=val` | Assign `val` to variable `var` before execution starts |

## Operands

`program` gives inline pattern-action rules when `-f` is absent. `file` lists
input files (defaults to `stdin`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Reads records from input files or `stdin`. Writes formatted output to `stdout`
and diagnostics to `stderr`.

## Exit Status

`0` on success (or the `exit` status value). Non-zero on syntax or I/O errors.

## Examples

```sh
awk -F: '{print $1}' /etc/nsswitch.conf
awk -v n=2 '{print $1, NR + n}' /tmp/data.txt
```

## See Also

- [sed](sed.md)
- [grep](grep.md)
- [Utilities Reference](index.md)
