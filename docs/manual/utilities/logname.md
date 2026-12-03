# logname

Print the current user login name.

## Synopsis

```sh
logname
```

## Description

`logname` queries `getlogin()` and prints the login name associated with the
calling session.

## Options

Accepts no command-line options in the current build.

## Operands

`logname` takes no operands.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes the login name followed by a newline to `stdout`.

## Exit Status

`0` on success. Non-zero if no login name is available.

## Examples

```sh
logname
```

## See Also

- [id](id.md)
- [tty](tty.md)
- [Utilities Reference](index.md)
