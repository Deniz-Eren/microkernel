# basename

Return the non-directory portion of a pathname.

## Synopsis

```sh
basename [--] string [suffix]
```

## Description

`basename` treats `string` as a pathname and writes the last pathname component
to `stdout`. When the `suffix` operand matches the end of that component,
`basename` removes it too. A string that consists only of `/` characters gives
`/`. The asynchronous events follow the default behavior.

## Options

| Option | Behavior |
| --- | --- |
| `--` | End option processing |

`basename` takes no other options, so option-like words stay plain operands.

## Operands

`string` is the input pathname. The optional `suffix` is removed from the result
when it matches the end of the component and is not the whole component. A
non-matching `suffix` is not an error and leaves the result unchanged.

## Environment

`basename` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`,
and `LC_MESSAGES`. It also calls `catopen("basename", NL_CAT_LOCALE)` so
`NLSPATH` resolves localized diagnostic message catalogs when present, and falls
back to English diagnostics when no catalog is installed.

## Input and Output

`basename` does not read `stdin` and does not open input or output files.
`stdout` carries the result in the `"%s\n"` format. `stderr` carries only a
diagnostic message for an invalid operand count.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | Successful completion |
| `>0` | An error occurred |

## Examples

```sh
basename /usr/lib///
basename /tmp/archive.tar .tar
```

The first example prints `lib`. The second example prints `archive`.

## See Also

- [dirname](dirname.md)
- [realpath](realpath.md)
- [Utilities Reference](index.md)
