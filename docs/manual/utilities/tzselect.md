# tzselect

Interactively select a timezone identifier.

## Synopsis

```sh
tzselect
```

## Description

`tzselect` is the `tzcode` shell helper installed at `/usr/bin/tzselect` that
guides users to pick a valid `TZ` zone name from `/usr/share/zoneinfo`.

## Options

Accepts no command-line options in the current build.

## Operands

`tzselect` accepts no required operands.

## Environment

Uses `/usr/share/zoneinfo` data installed in the boot archive.

## Input and Output

Prompts interactively on `stderr` and writes the chosen `TZ` string to `stdout`.

## Exit Status

`0` on success. Non-zero on abort or missing zone data.

## Examples

```sh
tzselect
```

## See Also

- [zdump](zdump.md)
- [zic](zic.md)
- [Utilities Reference](index.md)
