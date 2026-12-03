# localedef

Compile locale definition files.

## Synopsis

```sh
localedef [-c] [-f charmap] [-i sourcefile] [-u codeset] [-w] [--] name
```

## Description

`localedef` parses locale source and charmap descriptions and registers or
validates a compiled locale definition.

## Options

| Option | Behavior |
| --- | --- |
| `-c` | Force output creation even when warnings occur |
| `-f charmap` | Specify the character map file |
| `-i sourcefile` | Specify the locale definition input file |
| `-u codeset` | Specify the target codeset name |
| `-w` | Suppress warning diagnostics |
| `--` | End option processing |

## Operands

`name` gives the target locale output name.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Reads definition files and writes diagnostics to `stderr`.

## Exit Status

`0` on success. Non-zero on syntax or I/O errors.

## Examples

```sh
localedef -c -f UTF-8 -i C /tmp/C.UTF-8
```

## See Also

- [locale](locale.md)
- [iconv](iconv.md)
- [Utilities Reference](index.md)
