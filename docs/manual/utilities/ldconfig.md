# ldconfig

Update shared library DT_SONAME symbolic links.

## Synopsis

```sh
ldconfig [directory...]
```

## Description

`ldconfig` scans directories listed on the command line (or `/etc/ld.so.conf`
plus `/boot`, `/lib`, and `/usr/lib`) and maintains `DT_SONAME` symbolic links
for ELF shared objects.

## Options

Accepts no command-line options in the current build.

## Operands

`directory` lists optional directories to scan instead of `/etc/ld.so.conf`.
Standard compatibility flags (`-n`, `-v`, `-N`, `-X`) are accepted and ignored.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Updates symlinks on disk and prints a scan summary line to `stdout`.

## Exit Status

`0` on success. Non-zero on fatal errors.

## Examples

```sh
ldconfig
ldconfig /tmp/lib
```

## See Also

- [ldd](ldd.md)
- [Dynamic Linking](../architecture/dynamic-linking.md)
- [Utilities Reference](index.md)
