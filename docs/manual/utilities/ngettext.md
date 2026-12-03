# ngettext

Look up a plural-form localized message string.

## Synopsis

```sh
ngettext [-d domain] [-e] [-E] [--] [domain] msgid msgid_plural count
```

## Description

`ngettext` selects singular or plural translated text from a `.mo` message
catalog based on `count`.

## Options

| Option | Behavior |
| --- | --- |
| `-d domain` | Select the text domain |
| `-e` | Enable backslash escape expansion |
| `-E` | Disable backslash escape expansion |
| `--` | End option processing |

## Operands

`domain` optionally selects the domain. `msgid`, `msgid_plural`, and `count`
specify the singular key, plural key, and integer count.

## Environment

`TEXTDOMAIN` sets the default domain. `TEXTDOMAINDIR` sets the catalog
directory.

## Input and Output

Writes the selected singular or plural string to `stdout`.

## Exit Status

`0` on success. Non-zero on invalid options or missing operands.

## Examples

```sh
ngettext -d app '1 file' '%d files' 2
```

## See Also

- [gettext](gettext.md)
- [msgfmt](msgfmt.md)
- [Utilities Reference](index.md)
