# logger

Write messages to the system log.

## Synopsis

```sh
logger [-i] [-s] [-p priority] [-t tag] [message...]
```

## Description

`logger` sends text messages to the system log interface through `libc`
`syslog()`.

## Options

| Option | Behavior |
| --- | --- |
| `-i` | Include the process ID in each log entry |
| `-p priority` | Set facility and severity priority |
| `-s` | Copy log messages to `stderr` |
| `-t tag` | Prefix each log entry with `tag` |

## Operands

`message` gives the text to log. When omitted, `logger` reads lines from
`stdin`.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes log records through `syslog()` and optionally copies them to `stderr`.

## Exit Status

`0` on success. Non-zero on invalid options.

## Examples

```sh
logger -s -t demo 'service started'
```

## See Also

- [write](write.md)
- [sh](sh.md)
- [Utilities Reference](index.md)
