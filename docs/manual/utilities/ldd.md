# ldd

Print shared library dependencies of a dynamically linked ELF executable or
shared object.

## Synopsis

```sh
ldd file...
```

## Description

`ldd` invokes `/boot/ld.so` in trace mode (`LD_TRACE_LOADED_OBJECTS=1`) to
inspect `DT_NEEDED` entries of each target ELF binary without running its entry
point or constructors. It prints each resolved library path and load address to
`stdout`.

## Options

`ldd` accepts no command-line options. You can also trigger trace mode on a
dynamic executable directly by setting `LD_TRACE_LOADED_OBJECTS=1` in the
environment.

## Operands

- `file`: Path to one or more 64-bit ELF dynamic executables or shared objects.

## Environment

- `LD_LIBRARY_PATH`: Additional colon-separated directories searched before
  `/etc/ld.so.cache` and default library directories.
- `LD_TRACE_LOADED_OBJECTS`: When set to `1`, causes `/boot/ld.so` to print
  resolved dependencies and exit instead of executing the program.

## Input and Output

Reads ELF headers and dynamic tables from each target file. Writes resolved
shared objects to `stdout` through `ldso_fd_write` (supporting pipes and file
redirection) and error diagnostics to `stderr`.

## Exit Status

- `0`: All specified ELF binaries were inspected successfully.
- Non-zero: `ldd` failed to open, map, or parse a file as a dynamic ELF binary.

## Examples

```sh
ldd /boot/sh
ldd /usr/bin/tar
LD_LIBRARY_PATH=/tmp/lib ldd /tmp/myapp
```

## See Also

- [Dynamic Linking and Shared Libraries](../architecture/dynamic-linking.md)
- [Libraries Reference](../programming/libraries/index.md)
