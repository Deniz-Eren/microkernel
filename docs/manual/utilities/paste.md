# paste

Merge corresponding lines of files.

## Synopsis

```sh
paste [-s] [-d list] file...
```

## Description

`paste` joins the corresponding lines of each input file with delimiters and
writes the merged lines to `stdout`. The asynchronous events follow the default
behavior.

## Options

| Option | Behavior |
| --- | --- |
| `-d list` | Use the characters in `list` circularly as delimiters |
| `-s` | Join all lines of each file into one line |
| `--` | End option processing |

A `-d list` element reads the `\n`, `\t`, `\\`, and `\0` escapes. The `\0`
escape gives the empty string delimiter. A multibyte character is one delimiter
element in an active multibyte locale.

## Operands

`file` lists input paths and requires at least one operand. A `-` operand
selects `stdin`, and each `-` instance reads `stdin` circularly, one line at a
time.

## Environment

`paste` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`, and
`LC_MESSAGES`. `paste` defines no message catalogs.

## Input and Output

`paste` reads only the input files and `stdin`, and it writes no output files.
In the default mode, `paste` joins corresponding lines and ends each line with a
newline. End-of-file on one input acts as empty lines until every input reaches
end-of-file. In the `-s` mode, `paste` joins the lines of each file into one
line and resets the delimiter list for each file. An empty file gives a line
with only a newline. `stderr` carries the usage diagnostic and the `perror()`
diagnostic for files that cannot be opened or read.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | All input was processed successfully |
| `1` | An option, operand, input, or `stdout` error occurred |

In the default mode, an input that cannot be opened gives a diagnostic and no
`stdout` output. In the `-s` mode, `paste` continues with the remaining files
after such an error.

## Examples

```sh
paste -d: /tmp/names.txt /tmp/ids.txt
paste -s /tmp/data.txt
```

The first example joins the two files with colon delimiters. The second example
joins all lines of the file into one line.

## See Also

- [cut](cut.md)
- [join](join.md)
- [Utilities Reference](index.md)
