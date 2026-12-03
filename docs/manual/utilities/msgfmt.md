# msgfmt

Compile portable object (.po) files into binary (.mo) catalogs.

## Synopsis

```sh
msgfmt [-c] [-D dir] [-f] [-o file] [-v] [--] file.po...
```

## Description

`msgfmt` parses gettext `.po` translation files and writes binary GNU/POSIX
`.mo` message catalogs.

## Options

| Option | Behavior |
| --- | --- |
| `-c` | Check header and format syntax |
| `-D dir` | Add `dir` to input search paths |
| `-f` | Include fuzzy entries in output |
| `-o file` | Write binary catalog to `file` (default `messages.mo`) |
| `-v` | Print verbose statistics |
| `--` | End option processing |

## Operands

`file.po` lists one or more `.po` source files.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Reads `.po` files and writes the binary `.mo` output file.

## Exit Status

`0` on success. Non-zero on parse or write errors.

## Examples

```sh
msgfmt -o /tmp/app.mo /tmp/app.po
```

## See Also

- [gettext](gettext.md)
- [ngettext](ngettext.md)
- [Utilities Reference](index.md)
