# grep

Search files for lines matching a pattern.

## Synopsis

```sh
grep [-E | -F] [-c | -l | -q] [-i] [-n] [-s] [-v] [-x] \
  [-e pattern]... [-f file]... [--] [pattern] [file...]
```

## Description

`grep` searches input files or `stdin` for lines matching basic regular
expressions, extended regular expressions (`-E`), or fixed strings (`-F`).

## Options

| Option | Behavior |
| --- | --- |
| `-E` | Interpret patterns as extended regular expressions |
| `-F` | Interpret patterns as fixed literal strings |
| `-c` | Print only the count of matching lines |
| `-e pattern` | Add `pattern` to the search pattern list |
| `-f file` | Read search patterns from `file` |
| `-i` | Ignore letter case |
| `-l` | Print only filenames containing matches |
| `-n` | Prefix each output line with its 1-based line number |
| `-q` | Suppress normal output and exit on first match |
| `-s` | Suppress error messages for unreadable files |
| `-v` | Select non-matching lines |
| `-x` | Match only whole lines |

## Operands

`pattern` gives the search pattern when `-e` and `-f` are absent. `file` lists
input paths.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes matching lines or counts to `stdout` and errors to `stderr`.

## Exit Status

`0` if at least one line matched. `1` if no lines matched. `>1` on errors.

## Examples

```sh
grep -n 'root' /etc/nsswitch.conf
grep -E '^[a-z]+' /tmp/input.txt
```

## See Also

- [sed](sed.md)
- [awk](awk.md)
- [Utilities Reference](index.md)
