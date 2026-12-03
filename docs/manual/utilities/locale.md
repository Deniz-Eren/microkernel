# locale

Display current locale settings and categories.

## Synopsis

```sh
locale [-a | -m]
locale [-ck] name...
```

## Description

`locale` displays active locale environment variables (`LANG`, `LC_*`),
available locales (`-a`), charmaps (`-m`), or category keywords.

## Options

| Option | Behavior |
| --- | --- |
| `-a` | List available locales |
| `-c` | Print category names for requested keywords |
| `-k` | Print `keyword=value` format |
| `-m` | List available character maps |
| `--` | End option processing |

## Operands

`name` lists optional locale category or keyword names to inspect.

## Environment

Reads `LANG` and `LC_ALL` to report active locale categories.

## Input and Output

Writes locale settings or keyword definitions to `stdout`.

## Exit Status

`0` on success. Non-zero on unknown keywords or bad options.

## Examples

```sh
locale
locale -a
```

## See Also

- [localedef](localedef.md)
- [iconv](iconv.md)
- [Utilities Reference](index.md)
