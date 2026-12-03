# gencat

Generate a formatted message catalog from text sources.

## Synopsis

```sh
gencat catfile msgfile...
```

## Description

`gencat` parses POSIX message source files (`$set`, `$delset`, `$quote`,
numbered messages) and compiles them into a binary catalog file.

## Options

Accepts no command-line options in the current build.

## Operands

`catfile` is the output catalog path. `msgfile` lists one or more message source
files.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Reads message sources and writes or updates `catfile`. Diagnostics write to
`stderr`.

## Exit Status

`0` on success. Non-zero on parse or file I/O errors.

## Examples

```sh
gencat /tmp/app.cat /tmp/app.msg
```

## See Also

- [msgfmt](msgfmt.md)
- [gettext](gettext.md)
- [Utilities Reference](index.md)
