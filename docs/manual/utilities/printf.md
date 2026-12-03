# printf

Format and print arguments.

## Synopsis

```sh
printf [--] format [argument...]
```

## Description

`printf` formats `argument` operands according to C-style conversion specifiers
(`%s`, `%d`, `%u`, `%x`, `%o`, `%c`, `%f`, `%%`) and backslash escapes.

## Options

| Option | Behavior |
| --- | --- |
| `--` | End option processing |

## Operands

`format` is the format string. `argument` values fill conversion specifiers
(reused until all arguments are consumed).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes formatted output to `stdout` with no automatic trailing newline.

## Exit Status

`0` on success. Non-zero on conversion or write errors.

## Examples

```sh
printf '%s: %d\n' items 42
```

## See Also

- [echo](echo.md)
- [sh](sh.md)
- [Utilities Reference](index.md)
