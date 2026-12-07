# env

Set the environment for command invocation.

## Synopsis

```sh
env [-i] [--] [name=value...] [utility [argument...]]
```

## Description

`env` obtains the current environment, modifies it according to its arguments,
and invokes `utility` with the modified environment. When no `utility` operand
is given, `env` writes the resulting environment to `stdout`. The asynchronous
events follow the default behavior.

## Options

| Option | Behavior |
| --- | --- |
| `-i` | Ignore the inherited environment completely |
| `--` | End option processing |

## Operands

A `name=value` operand modifies the execution environment before `utility` runs.
A later assignment replaces an earlier one with the same name. `utility` names
the program to invoke, and `argument` strings pass to it. A leading `-` argument
gives unspecified results, and this implementation treats it like `-i`.

## Environment

`env` calls `setlocale(LC_ALL, "")` to honor `LANG`, `LC_ALL`, `LC_CTYPE`, and
`LC_MESSAGES` for its diagnostics. `PATH` determines the location of `utility`.
When a `PATH` operand is given, `env` uses that value in the search for
`utility`.

## Input and Output

`env` does not read `stdin`, input files, or output files. Without a `utility`
operand, each environment pair goes to `stdout` in the `"%s=%s\n"` format. With
a `utility` operand, `env` writes nothing to `stdout`. `stderr` carries usage
diagnostics for bad options and the `perror()` diagnostic for bad assignments or
a utility that fails to execute.

## Exit Status

| Value | Meaning |
| --- | --- |
| `0` | `env` completed successfully |
| `1` | An option, assignment, or `stdout` write error occurred |
| `126` | `utility` was found but cannot be invoked |
| `127` | `utility` cannot be found |

When `env` invokes `utility`, its exit status is the exit status of `utility`.

## Examples

```sh
env
env -i PATH=/bin:/boot sh -c 'echo $PATH'
env -i EDITOR=vim make
```

The first example prints the active environment. The second example runs `sh`
with only the given `PATH`. The third example runs `make` with `EDITOR` set.

## See Also

- [nice](nice.md)
- [sh](sh.md)
- [Utilities Reference](index.md)
