# crontab

Manage per-user scheduled job tables.

## Synopsis

```sh
crontab [file]
crontab [-e | -l | -r]
```

## Description

`crontab` installs, lists, edits, or removes scheduled cron job entries stored
in the spool table.

## Options

| Option | Behavior |
| --- | --- |
| `-e` | Edit the current crontab using `$VISUAL` or `$EDITOR` |
| `-l` | Write the current crontab to `stdout` |
| `-r` | Remove the current crontab |

## Operands

`file` installs a new crontab from a file (or `stdin` when omitted without
flags).

## Environment

`VISUAL` and `EDITOR` select the editor command for `-e`.

## Input and Output

Reads table lines from `file` or `stdin`. Writes table contents on `-l` to
`stdout`.

## Exit Status

`0` on success. Non-zero on invalid options or spool errors.

## Examples

```sh
crontab /tmp/my.cron
crontab -l
```

## See Also

- [at](at.md)
- [batch](batch.md)
- [Utilities Reference](index.md)
