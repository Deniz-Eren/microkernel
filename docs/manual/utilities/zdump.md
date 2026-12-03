# zdump

Display current time or transition dates for timezones.

## Synopsis

```sh
zdump [-v] [-c [loyear,]hiyear] zonename...
```

## Description

`zdump` is the `tzcode` timezone inspection tool installed at `/usr/bin/zdump`
that prints formatted times and DST transitions from `/usr/share/zoneinfo`.

## Options

- `-v`: Print verbose transition details for each timezone.
- `-c [loyear,]hiyear`: Restrict verbose transition output to the given year
  range.

## Operands

`zonename` lists one or more IANA timezone names (such as `UTC` or
`Australia/Sydney`).

## Environment

Uses `/usr/share/zoneinfo` installed in the boot archive.

## Input and Output

Writes formatted timezone output to `stdout`.

## Exit Status

`0` on success. Non-zero on invalid options or missing zone files.

## Examples

```sh
zdump UTC Australia/Sydney
```

## See Also

- [zic](zic.md)
- [tzselect](tzselect.md)
- [Utilities Reference](index.md)
