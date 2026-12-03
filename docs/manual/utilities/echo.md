# echo

Write arguments to standard output.

## Synopsis

```sh
echo [-n] [string...]
```

## Description

`echo` writes space-separated `string` operands to `stdout` followed by a
newline (omitted when `-n` is passed).

## Options

| Option | Behavior |
| --- | --- |
| `-n` | Suppress the trailing newline |

## Operands

`string` lists zero or more words to print.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes formatted text to `stdout`.

## Exit Status

`0` on success. Non-zero on write errors.

## Examples

```sh
echo hello world
echo -n prompt:
```

## See Also

- [printf](printf.md)
- [sh](sh.md)
- [Utilities Reference](index.md)
