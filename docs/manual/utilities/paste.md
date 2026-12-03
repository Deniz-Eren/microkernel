# paste

Merge corresponding lines of files.

## Synopsis

```sh
paste [-s] [-d list] file...
```

## Description

`paste` joins lines from multiple input files side by side with a delimiter
(default tab), or joins all lines of each file serially with `-s`.

## Options

| Option | Behavior |
| --- | --- |
| `-d list` | Cycle through delimiter characters in `list` |
| `-s` | Merge all lines of one file at a time into a single line |

## Operands

`file` lists input paths (use `-` for `stdin`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes merged lines to `stdout` and errors to `stderr`.

## Exit Status

`0` on success. Non-zero if an input file cannot be opened.

## Examples

```sh
paste -d, /tmp/col1.txt /tmp/col2.txt
```

## See Also

- [cut](cut.md)
- [join](join.md)
- [Utilities Reference](index.md)
