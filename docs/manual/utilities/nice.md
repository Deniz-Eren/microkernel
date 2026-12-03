# nice

Run a utility with a modified scheduling priority.

## Synopsis

```sh
nice [-n increment] utility [argument...]
```

## Description

`nice` adjusts the process nice value (default `+10`, clamped to `-20..19`)
through `ProcSetNice()` and executes `utility`.

## Options

| Option | Behavior |
| --- | --- |
| `-n increment` | Add signed integer `increment` to the current nice value |

## Operands

`utility` and `argument` specify the command to run.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Passes `stdin`, `stdout`, and `stderr` directly to `utility`.

## Exit Status

Returns the exit status of `utility`. Returns `126` or `127` if `utility` fails
to launch.

## Examples

```sh
nice -n 5 ls /boot
```

## See Also

- [renice](renice.md)
- [ps](ps.md)
- [Utilities Reference](index.md)
