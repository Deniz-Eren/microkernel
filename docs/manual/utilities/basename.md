# basename

Return the non-directory portion of a pathname.

## Synopsis

```sh
basename [--] string [suffix]
```

## Description

`basename` removes leading directory components from `string` and prints the
final filename component. When `suffix` matches the end, `basename` removes it
too.

## Options

| Option | Behavior |
| --- | --- |
| `--` | End option processing |

## Operands

`string` is the input pathname. Optional `suffix` strips a matching trailing
string.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes the resulting basename followed by a newline to `stdout`.

## Exit Status

`0` on success. Non-zero when operand count is invalid.

## Examples

```sh
basename /usr/bin/tar
basename /tmp/archive.tar .tar
```

## See Also

- [dirname](dirname.md)
- [realpath](realpath.md)
- [Utilities Reference](index.md)
