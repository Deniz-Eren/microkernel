# getent

Look up entries from libc NSS databases.

## Synopsis

```sh
getent database [key...]
```

## Description

`getent` queries `libc` NSS databases (`passwd`, `group`, `hosts`, `services`,
`protocols`) using `/etc/nsswitch.conf` and prints matching records.

## Options

Accepts no command-line options in the current build.

## Operands

`database` names the NSS database. Optional `key` operands filter specific
entries.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes matching database records to `stdout` and errors to `stderr`.

## Exit Status

`0` when all requested keys are found. Non-zero on unknown database or missing
keys.

## Examples

```sh
getent passwd root
getent hosts localhost
```

## See Also

- [id](id.md)
- [getconf](getconf.md)
- [Utilities Reference](index.md)
