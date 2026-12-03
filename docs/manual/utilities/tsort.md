# tsort

Perform a topological sort on directed pairs.

## Synopsis

```sh
tsort [--] [file]
```

## Description

`tsort` reads whitespace-separated node pairs from `file` or `stdin` and writes
a total ordering consistent with all directed edges.

## Options

| Option | Behavior |
| --- | --- |
| `--` | End option processing |

## Operands

Optional `file` names the input pair file (defaults to `stdin`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes sorted node names one per line to `stdout` and cycle diagnostics to
`stderr`.

## Exit Status

`0` on success. Non-zero if the input contains an odd token count or a cycle.

## Examples

```sh
printf 'a b\nb c\n' | tsort
```

## See Also

- [sort](sort.md)
- [uniq](uniq.md)
- [Utilities Reference](index.md)
