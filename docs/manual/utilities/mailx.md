# mailx

Send and read local mail messages.

## Synopsis

```sh
mailx [-e | -H] [-f file] [-F] [-i] [-n] [-N] [-s subject] \
  [-c cc] [-b bcc] [-r from] [-u user] [address...]
```

## Description

`mailx` sends mail messages to local recipients or reads messages from a mailbox
file.

## Options

| Option | Behavior |
| --- | --- |
| `-b bcc` | Add blind carbon-copy recipient |
| `-c cc` | Add carbon-copy recipient |
| `-e` | Check whether mail is present and exit with status only |
| `-f file` | Read messages from mailbox `file` |
| `-F` | Record outgoing mail in a file named after the recipient |
| `-H` | Print message headers only and exit |
| `-i` | Ignore terminal interrupts during composition |
| `-n` | Skip reading system startup files |
| `-N` | Suppress initial header summary |
| `-r from` | Set sender address |
| `-s subject` | Set message subject line |
| `-u user` | Read mailbox of `user` |

## Operands

`address` lists recipient addresses in send mode.

## Environment

`MAIL` specifies the default incoming mailbox path.

## Input and Output

Reads message text from `stdin` in send mode or writes mailbox summaries to
`stdout` in read mode.

## Exit Status

`0` on success. Non-zero when no mail exists (`-e`) or on errors.

## Examples

```sh
echo 'test body' | mailx -s 'hello' root
mailx -H
```

## See Also

- [write](write.md)
- [mesg](mesg.md)
- [Utilities Reference](index.md)
