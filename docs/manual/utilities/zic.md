# zic

Compile timezone description files into binary zoneinfo data.

## Synopsis

```sh
zic [-d directory] [-L leapfile] [filename...]
```

## Description

`zic` is the `tzcode` timezone compiler installed at `/usr/sbin/zic` that builds
binary TZif files from IANA rule sources.

## Options

| Option | Behavior |
| --- | --- |
| `-d directory` | Write compiled zone files under `directory` |
| `-L leapfile` | Include leap-second definitions from `leapfile` |

## Operands

`filename` lists timezone rule source files.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Reads rule files and writes compiled TZif files under the destination directory.

## Exit Status

`0` on success. Non-zero on parse or I/O errors.

## Examples

```sh
zic -d /tmp/zoneinfo /tmp/tzrules
```

## See Also

- [zdump](zdump.md)
- [tzselect](tzselect.md)
- [Utilities Reference](index.md)
