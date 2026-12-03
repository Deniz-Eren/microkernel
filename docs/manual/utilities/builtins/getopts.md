# getopts

Shell regular built-in command. Parse positional option arguments inside shell
scripts.

## Synopsis

```sh
getopts [--] optstring name [arg...]
```

## Description

`getopts` reads the next single-letter option from positional parameters (or
`arg...`), storing the option letter in `name` and any option argument in
`OPTARG`.

## Options

| Option | Behavior |
| --- | --- |
| `--` | End option processing |

## Operands

`optstring` lists valid option letters (append `:` for options taking an
argument). `name` is the shell variable to update.

## Environment

Reads and updates `OPTIND`, and sets `OPTARG`.

## Input and Output

Writes option error diagnostics to `stderr` unless `optstring` starts with `:`.

## Exit Status

`0` when an option is parsed. `1` when option parsing ends.

## Examples

```sh
while getopts 'ab:' opt; do echo "$opt $OPTARG"; done
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
