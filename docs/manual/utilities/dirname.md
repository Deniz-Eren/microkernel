# dirname

Return the directory portion of a pathname.

## Synopsis

```sh
dirname [--] string
```

## Description

`dirname` strips the trailing non-slash filename component from `string` and
prints the parent directory path (or `.` when no slash exists).

## Options

| Option | Behavior |
| --- | --- |
| `--` | End option processing |

## Operands

`string` is the pathname to inspect.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes the directory path followed by a newline to `stdout`.

## Exit Status

`0` on success. Non-zero on invalid operand count.

## Examples

```sh
dirname /usr/bin/tar
dirname file.txt
```

## See Also

- [basename](basename.md)
- [realpath](realpath.md)
- [Utilities Reference](index.md)
