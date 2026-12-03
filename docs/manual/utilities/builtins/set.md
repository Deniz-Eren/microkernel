# set

Shell special built-in command. Set or unset shell options and positional
parameters.

## Synopsis

```sh
set [-a] [-e] [-f] [-u] [-o option] [--] [argument...]
set [+a] [+e] [+f] [+u] [+o option]
```

## Description

`set` enables (`-`) or disables (`+`) shell options (`errexit`, `nounset`,
`noglob`, `allexport`, `pipefail`) and replaces positional parameters `$1..$N`.

## Options

- `-a / +a`: Enable or disable `allexport`.
- `-e / +e`: Enable or disable `errexit`.
- `-f / +f`: Enable or disable `noglob`.
- `-u / +u`: Enable or disable `nounset`.
- `-o / +o opt`: Enable, disable, or print named options (`pipefail`, `errexit`,
  `nounset`, `noglob`, `allexport`).
- `--`: Assign remaining operands as positional parameters.

## Operands

`argument` replaces `$1`, `$2`, and so on when provided.

## Environment

Updates shell option flags and positional parameters.

## Input and Output

Prints shell variables (no args) or option status (`-o` with no value) to
`stdout`.

## Exit Status

`0` on success. Non-zero on unknown options.

## Examples

```sh
set -e -u
set -- one two three
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
