# gettext

Look up a localized message string from a catalog.

## Synopsis

```sh
gettext [-d domain] [-e] [-E] [-n] [-s] [--] [domain] msgid
```

## Description

`gettext` looks up `msgid` in the active message catalog domain and prints the
translated string.

## Options

| Option | Behavior |
| --- | --- |
| `-d domain` | Select the text domain |
| `-e` | Enable backslash escape expansion |
| `-E` | Disable backslash escape expansion |
| `-n` | Suppress trailing newline in `-s` mode |
| `-s` | Behave like `echo` on translated arguments |
| `--` | End option processing |

## Operands

`domain` optionally selects the catalog domain. `msgid` is the message key to
translate.

## Environment

`TEXTDOMAIN` sets the default domain. `TEXTDOMAINDIR` sets the catalog
directory.

## Input and Output

Writes the translated text to `stdout`.

## Exit Status

`0` on success. Non-zero on invalid options or missing operands.

## Examples

```sh
gettext -d app 'Hello'
```

## See Also

- [ngettext](ngettext.md)
- [msgfmt](msgfmt.md)
- [Utilities Reference](index.md)
