# dirname

Return the directory portion of a pathname.

## Synopsis

```sh
dirname [--] string
```

## Description

`dirname` treats `string` as a pathname and writes the directory portion to
`stdout`. A string that contains no `/` character gives `.`. A string that
consists only of `/` characters gives `/`. Trailing `/` characters that are not
leading do not count as part of the pathname. The asynchronous events follow the
default behavior.

## Options

| Option | Behavior |
| --- | --- |
| `--` | End option processing |

`dirname` takes no other options, so option-like words stay plain operands.

## Operands

`string` is the input pathname. `dirname` accepts exactly one operand and does
not read further operands.

## Environment

`dirname` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`,
and `LC_MESSAGES`. It also calls `catopen("dirname", NL_CAT_LOCALE)` so
`NLSPATH` resolves localized diagnostic message catalogs when present, and falls
back to English diagnostics when no catalog is installed.

## Input and Output

`dirname` does not read `stdin` and does not open input or output files.
`stdout` carries the result in the `"%s\n"` format. `stderr` carries only a
diagnostic message for an invalid operand count.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | Successful completion |
| `>0` | An error occurred |

## Examples

```sh
dirname /usr/lib///
dirname a/
```

The first example prints `/usr`. The second example prints `.`.

## See Also

- [basename](basename.md)
- [realpath](realpath.md)
- [Utilities Reference](index.md)
