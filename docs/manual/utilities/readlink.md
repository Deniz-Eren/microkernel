# readlink

Display the contents of a symbolic link.

## Synopsis

```sh
readlink [-n] file
```

## Description

`readlink` reads the value stored in the symbolic link `file` and writes the raw
target string to `stdout`. The utility does not follow the link and does not
require the target to exist. Without `-n`, the output ends with one newline. The
asynchronous events follow the default behavior. If `file` is not a symbolic
link or cannot be read, `readlink` writes a diagnostic to `stderr` and gives a
non-zero exit status.

## Options

| Option | Behavior |
| --- | --- |
| `-n` | Do not output the trailing newline. This option can repeat |
| `--` | End option processing. Every argument after `--` counts as an operand |

The `--` form supports a link name that starts with a hyphen, for example
`readlink -- -link`. An unknown option, a missing operand, or an extra operand
writes `readlink: usage: readlink [-n] file` to `stderr` and gives exit status
`1`.

## Operands

`file` is the pathname of a symbolic link to read.

## Environment

`readlink` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`,
and `LC_MESSAGES`. `readlink` defines no message catalogs.

## Input and Output

`readlink` reads no `stdin` data and writes no output files. It writes the raw
link target to `stdout` and a growing heap buffer holds the target, so a long
target never truncates. A `stdout` write error writes a `stdout` diagnostic to
`stderr`.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | The link target printed successfully |
| `1` | An option, operand, link read, or `stdout` error occurred |

## Examples

```sh
ln -s /usr/bin/ldd /tmp/ldd-link
readlink /tmp/ldd-link
readlink -n /tmp/ldd-link
readlink -- -link
```

The first example creates a link and prints its target with a trailing newline.
The second example prints the same target without the newline. The third example
reads a link named `-link` after the end-of-options marker.

## See Also

- [ln](ln.md)
- [realpath](realpath.md)
- [Utilities Reference](index.md)
