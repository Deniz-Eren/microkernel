# tar

Create, list, and extract archive files (`bsdtar`).

## Synopsis

```sh
tar -c [-v] [-z] [-f archive] file...
tar -t [-v] [-z] [-f archive]
tar -x [-v] [-z] [-f archive] [-C dir]
```

## Description

`tar` is the dynamically linked `libarchive` `bsdtar` utility supporting
`ustar`, `pax`, and `gzip` (`libz.so.1`) archives.

## Options

| Option | Behavior |
| --- | --- |
| `-c` | Create a new archive |
| `-t` | List archive contents |
| `-x` | Extract files from an archive |
| `-f archive` | Specify archive filename (or `-` for `stdin`/`stdout`) |
| `-z` | Filter archive through `gzip` compression |
| `-v` | List processed filenames verbosely |
| `-C dir` | Change to `dir` before archiving or extracting |

## Operands

`file` lists paths to archive or extract.

## Environment

Uses standard `libarchive` environment variables when present.

## Input and Output

Reads or writes archive data via `-f archive` and prints verbose listings to
`stdout`/`stderr`.

## Exit Status

`0` on success. Non-zero on archive or I/O errors.

## Examples

```sh
tar -czf /tmp/pkg.tar.gz /tmp/dir
tar -tzf /tmp/pkg.tar.gz
```

## See Also

- [pax](pax.md)
- [Shared Libraries](../programming/libraries/third-party.md)
- [Utilities Reference](index.md)
