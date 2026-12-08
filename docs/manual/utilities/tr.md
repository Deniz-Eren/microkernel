# tr

Translate, squeeze, or delete characters from standard input.

## Synopsis

```sh
tr [-c | -C] [-s] string1 string2
tr -s [-c | -C] string1 [string2]
tr -d [-c | -C] string1
tr -ds [-c | -C] string1 string2
```

## Description

`tr` copies `stdin` to `stdout` while it changes characters. The plain form
translates characters of `string1` to the matching characters of `string2`. A
shorter `string2` extends its last character to cover the rest of `string1`. The
`-d` option deletes characters of `string1`. The `-s` option squeezes each run
of repeated characters in the squeeze set down to one character. The `-ds` form
deletes `string1` and then squeezes the runs of characters of `string2`.

The asynchronous events follow the default behavior. `SIGINT` and `SIGTERM`
terminate `tr`.

## Options

| Option | Behavior |
| --- | --- |
| `-c` / `-C` | Use the complement of `string1` |
| `-d` | Delete characters of `string1` |
| `-s` | Squeeze runs of repeated characters |
| `--` | End option processing |

`-d` with two operands requires `-s`. The `-s` option accepts one or two
operands. The plain form requires two operands. Invalid options, operand counts,
and set specifications write a diagnostic to `stderr` and give exit status `1`.

## Operands

`string1` and `string2` are character set specifications. Each specification
supports backslash escapes (`\a`, `\b`, `\f`, `\n`, `\r`, `\t`, `\v`, `\\`, and
one to three octal digits), character ranges (`a-z`), and the standard character
classes (`[:upper:]`, `[:lower:]`, `[:digit:]`, and the others).

A leading or trailing `-` outside a valid range stays a literal `-` character.
The last occurrence of a duplicate character in `string1` selects its mapping
character. The `-c` option replaces `string1` with all byte values that it does
not list.

The `string2` operand of the translation form accepts only the case classes
`[:upper:]` and `[:lower:]`. Each class must pair with the opposite case class
of `string1`. It also accepts the repeat notations `[c*n]`, `[c*]`, and `[c*0]`.
The `[c*]` and `[c*0]` fillers pad `string2` to the length of `string1`,
including any suffix elements. The repeat notation carries no special meaning in
`string1` and stays a literal character sequence there.

## Environment

`tr` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_COLLATE`,
`LC_CTYPE`, and `LC_MESSAGES`. `tr` defines no message catalogs.

## Input and Output

`tr` reads bytes from `stdin` and writes the changed bytes to `stdout`. It
copies binary bytes without change and keeps embedded NUL bytes. `stderr`
carries the diagnostics for invalid options, operands, and set specifications
and for read and write errors.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | The input was processed successfully |
| `1` | An option, operand, set, or I/O error occurred |

## Examples

```sh
echo hello | tr 'a-z' 'A-Z'
echo 'a   b' | tr -s ' '
tr -cd '[:digit:]' < /tmp/data.txt
```

The first example uppercases the lower-case letters of the input. The second
example squeezes each run of spaces down to one space. The third example keeps
only the digits of the input file.

## See Also

- [sed](sed.md)
- [cut](cut.md)
- [Utilities Reference](index.md)
