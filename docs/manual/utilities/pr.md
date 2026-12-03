# pr

Format text files for paginated printing.

## Synopsis

```sh
pr [-a] [-d] [-e[char][gap]] [-F] [-f] [-h header] [-i[char][gap]] \
  [-l lines] [-m] [-n[char][width]] [-o offset] [-r] [-s[char]] [-t] \
  [-w width] [--] [file...]
```

## Description

`pr` paginates text files with headers, line numbers, multi-column layouts, and
configurable page widths and lengths.

## Options

| Option | Behavior |
| --- | --- |
| `-a` | Fill multi-column output across rows |
| `-d` | Double-space output lines |
| `-F / -f` | Separate pages with form-feed characters |
| `-h header` | Use `header` in the page header instead of filename |
| `-l lines` | Set page length in lines (default `66`) |
| `-m` | Merge all input files in parallel columns |
| `-n` | Number output lines |
| `-o offset` | Indent each line by `offset` spaces |
| `-r` | Suppress warnings for unreadable files |
| `-s` | Separate columns with a single character |
| `-t` | Omit page headers and trailers |
| `-w width` | Set page width in columns (default `72`) |

## Operands

`file` lists input files (defaults to `stdin`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes paginated text to `stdout` and errors to `stderr`.

## Exit Status

`0` on success. Non-zero on invalid options or file errors.

## Examples

```sh
pr -t -n /tmp/notes.txt
```

## See Also

- [fold](fold.md)
- [lp](lp.md)
- [Utilities Reference](index.md)
