# at

Schedule deferred command execution.

## Synopsis

```sh
at [-m] [-f file] [-q queue] [-t time | timespec]
at -l [-q queue]
at -r job_id...
```

## Description

`at` reads commands from `stdin` or a file and queues them for later execution.
It also lists or removes queued jobs.

## Options

| Option | Behavior |
| --- | --- |
| `-f file` | Read commands from `file` instead of `stdin` |
| `-l` | List scheduled job identifiers |
| `-m` | Request mail notification after completion |
| `-q queue` | Select a single-letter job queue |
| `-r` | Remove one or more scheduled jobs |
| `-t time` | Specify start time in `[[CC]YY]MMDDhhmm[.SS]` form |

## Operands

`timespec` specifies the deferred run time. `job_id` names a job to remove with
`-r`.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Reads commands from `stdin` or `-f file` and writes job status to `stdout` and
errors to `stderr`.

## Exit Status

`0` on success. Non-zero on invalid options, bad time syntax, or queue errors.

## Examples

```sh
at -f /tmp/job.sh -t 202612031200
at -l
```

## See Also

- [batch](batch.md)
- [crontab](crontab.md)
- [Utilities Reference](index.md)
