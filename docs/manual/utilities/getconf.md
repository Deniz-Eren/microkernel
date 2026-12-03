# getconf

Query system and path configuration values.

## Synopsis

```sh
getconf [-v spec] system_var
getconf [-v spec] path_var pathname
```

## Description

`getconf` prints `sysconf()`, `pathconf()`, and `confstr()` values such as
`PAGE_SIZE`, `PATH`, `NAME_MAX`, and `LINE_MAX`.

## Options

| Option | Behavior |
| --- | --- |
| `-v spec` | Select a POSIX compilation environment specification |

## Operands

`system_var` or `path_var` names the configuration key. `pathname` supplies the
target path for path variables.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes the queried configuration value (or `undefined`) to `stdout`.

## Exit Status

`0` on success. Non-zero if the variable name is unknown or arguments are
invalid.

## Examples

```sh
getconf PAGE_SIZE
getconf NAME_MAX /tmp
```

## See Also

- [uname](uname.md)
- [locale](locale.md)
- [Utilities Reference](index.md)
