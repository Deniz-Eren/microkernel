# sshd

OpenSSH secure shell daemon.

## Synopsis

```sh
sshd [-D] [-e] [-f config_file] [-h host_key_file] [-p port] [options...]
```

## Description

`sshd` is the dynamically linked OpenSSH server daemon running over `/dev/net`
and `ttyserv` PTYs.

## Options

| Option | Behavior |
| --- | --- |
| `-D` | Run in the foreground without detaching |
| `-e` | Send debug logs to `stderr` |
| `-f config_file` | Use an alternate `sshd_config` file |
| `-h host_key_file` | Specify a host private key file |
| `-p port` | Listen on TCP `port` |

## Operands

Accepts standard OpenSSH `sshd` configuration options.

## Environment

Passes client `TERM` and session environment into spawned shells.

## Input and Output

Listens for SSH connections on `/dev/net` and allocates PTYs through `ttyserv`.

## Exit Status

`0` on clean shutdown. Non-zero on configuration or bind errors.

## Examples

```sh
/boot/sshd -D -e -f /mnt/etc/ssh/sshd_config
```

## See Also

- [sshd-setup](sshd-setup.md)
- [Networking and OpenSSH](../administration/networking-and-ssh.md)
- [Utilities Reference](index.md)
