# tail

Output the last part of files.

## Synopsis

```sh
tail [-f] [-c number | -n number] [file]
```

## Description

`tail` writes the trailing lines or bytes of one input to `stdout`. The default
count is the last `10` lines. A `number` with a leading `+` starts at line or
byte `+N`. A plain `N` or `-N` number selects the last `N` lines or bytes. A
line count treats a final line without a newline as a line.

The asynchronous events follow the default behavior, so `SIGINT` and `SIGTERM`
terminate `tail`.

## Options

| Option | Behavior |
| --- | --- |
| `-c number` | Count the trailing size in bytes |
| `-f` | Follow appended data as the file grows |
| `-n number` | Count the trailing size in lines |
| `--` | End option processing |

Each `number` takes an optional leading `+` or `-` and one or more ASCII digits.
A `+N` number starts at line or byte `N`, and `+0` and `+1` both start at the
first line or byte. A `0` or `-0` count selects no initial input. The last `-c`
or `-n` option wins when the command gives more than one. Invalid counts,
options, and operands write a diagnostic to `stderr` and give exit status `1`.

With `-f`, `tail` stays alive after the initial output and copies appended data
from a regular file or a named FIFO. It polls for new data with short sleeps
between reads. With no `file` operand and `stdin` on a pipe, `tail` ignores `-f`
and exits with status `0`.

## Operands

`file` names the single input. `tail` reads `stdin` when it has no operand, and
a `-` operand selects `stdin`. More than one operand writes a usage diagnostic
and gives exit status `1`.

## Environment

`tail` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`, and
`LC_MESSAGES`. `tail` defines no message catalogs.

## Input and Output

`tail` reads only the input file or `stdin` and writes the selected trailing
data to `stdout`. It copies binary bytes without change and keeps embedded NUL
bytes. `stderr` carries the usage diagnostic for bad options and counts and the
`perror()` diagnostic for input and output errors.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | The input was processed successfully |
| `1` | An option, count, operand, or I/O error occurred |

## Examples

```sh
tail -n 20 /tmp/output.log
tail -f /tmp/output.log
tail -c 512 /tmp/data.bin
```

The first example writes the last 20 lines of `/tmp/output.log`. The second
example follows appended lines as the log grows. The third example writes the
last 512 bytes of a binary file.

## See Also

- [head](head.md)
- [cat](cat.md)
- [Utilities Reference](index.md)
