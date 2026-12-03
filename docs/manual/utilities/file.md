# file

Classify file types by metadata and content signatures.

## Synopsis

```sh
file [-d] [-h] [-i] [-L] [-m file] [-M file] path...
```

## Description

`file` inspects directory metadata and header signatures (such as ELF, archives,
scripts, and text) to report each file type.

## Options

| Option | Behavior |
| --- | --- |
| `-d` | Apply default built-in magic tests |
| `-h` | Do not follow symbolic links |
| `-i` | Do not classify regular file contents beyond basic type |
| `-L` | Follow symbolic links |
| `-m file` | Use an additional magic file |
| `-M file` | Use only the specified magic file |

## Operands

`path` lists one or more files to classify.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes `<path>: <description>` lines to `stdout` and errors to `stderr`.

## Exit Status

`0` on success. Non-zero if options are invalid or files cannot be inspected.

## Examples

```sh
file /boot/sh /etc/ld.so.conf
```

## See Also

- [ls](ls.md)
- [strings](strings.md)
- [Utilities Reference](index.md)
