# tsort

Perform a topological sort on directed pairs.

## Synopsis

```sh
tsort [-w] [--] [file]
```

## Description

`tsort` reads node pairs from `file` or `stdin`. The tokens are separated by
`<blank>` and `<newline>` characters. Each pair gives one directed edge from the
first node to the second node. `tsort` writes one linear ordering that follows
all edges. Empty and whitespace-only inputs give empty output and exit status
`0`.

A self-pair like `a a` records the node `a` without adding a dependency edge.
Duplicate edges count once and do not double-count the in-degree. An odd token
count gives a diagnostic, empty `stdout`, and exit status `1`.

A cycle gives a diagnostic that names the nodes inside the cycle. The utility
breaks the cycle deterministically and emits every node exactly once. Without
`-w`, a cycle gives exit status `1`. With `-w`, the exit status gives the number
of cycles found in the input. The asynchronous events follow the default
behavior.

## Options

| Option | Behavior |
| --- | --- |
| `-w` | Set the exit status to the number of cycles found |
| `--` | End option processing |

The `-w` option caps the cycle count at `124`, the maximum of this build. With
`-w` and no cycles, the exit status is `0` unless another error occurs. An
unknown option writes `tsort: usage: tsort [-w] [file]` to `stderr` and gives
exit status `1`.

## Operands

`file` names the input pair file. The default is `stdin`. A `-` operand also
selects `stdin`. More than one operand writes the usage diagnostic and gives
exit status `1`.

## Environment

`tsort` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`, and
`LC_MESSAGES`. `tsort` defines no message catalogs.

## Input and Output

`tsort` reads pairs from `file` and writes one node name per line to `stdout`.
The `stderr` stream carries the usage diagnostic, the odd token count
diagnostic, the cycle diagnostic, and the `perror()` stream error diagnostics. A
write error on `stdout` gives a diagnostic and exit status `1`.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | `tsort` sorted the pairs, and `-w` found no cycles |
| `1` | An option, operand, token count, cycle, or stream error occurred |
| `1`-`124` | With `-w`, the number of cycles found in the input |

With `-w` and more cycles than `124`, the exit status is `124`. A missing input
file, a directory operand, a read error, and a write error each give a
diagnostic. Each of these cases gives exit status `1`.

## Examples

```sh
printf 'b c\nc d\n' | tsort
tsort pairs.txt
tsort -w pairs.txt
```

The first example reads pairs from `stdin` and writes `b`, `c`, then `d`. The
second example reads pairs from `pairs.txt`. The third example reports the cycle
count of `pairs.txt` in the exit status.

## See Also

- [sort](sort.md)
- [uniq](uniq.md)
- [Utilities Reference](index.md)
