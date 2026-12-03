# lp

Submit files to the print spool queue.

## Synopsis

```sh
lp [-c] [-d dest] [-m] [-n copies] [-o option] [-s] [-t title] [-w] [file...]
```

## Description

`lp` spools files or `stdin` into the local print spool queue directory and
reports the assigned request ID.

## Options

| Option | Behavior |
| --- | --- |
| `-c` | Copy files immediately into the spool |
| `-d dest` | Select destination printer queue |
| `-m` | Request mail notification after printing |
| `-n copies` | Specify number of copies |
| `-o option` | Pass printer-specific option |
| `-s` | Suppress request ID output |
| `-t title` | Set banner title |
| `-w` | Request terminal notification after printing |

## Operands

`file` lists files to spool (defaults to `stdin`).

## Environment

`LPDEST` and `PRINTER` set the default printer destination when `-d` is omitted.

## Input and Output

Reads input files and writes the job request ID to `stdout` unless `-s` is set.

## Exit Status

`0` on success. Non-zero on invalid options or spool errors.

## Examples

```sh
lp -d default /tmp/report.txt
```

## See Also

- [pr](pr.md)
- [at](at.md)
- [Utilities Reference](index.md)
