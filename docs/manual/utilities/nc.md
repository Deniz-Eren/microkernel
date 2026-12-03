# nc

TCP and UDP network client and listener utility.

## Synopsis

```sh
nc [-k] [-l] [-u] [-p port] [-w timeout] [-e cmd] [host] [port]
```

## Description

`nc` opens raw TCP or UDP connections over `/dev/net`, listens for incoming
connections (`-l`), and can connect a command (`-e`) to the socket.

## Options

| Option | Behavior |
| --- | --- |
| `-e cmd` | Execute `cmd` with socket connected to `stdin` and `stdout` |
| `-k` | Keep listening for additional connections in `-l` mode |
| `-l` | Listen for incoming connections instead of initiating one |
| `-p port` | Bind local source port |
| `-u` | Use UDP instead of TCP |
| `-w timeout` | Set connection or I/O timeout in seconds |

## Operands

`host` and `port` identify the remote endpoint (or listen port with `-l`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Relays bytes between `stdin`/`stdout` and the network socket.

## Exit Status

`0` on clean connection close. Non-zero on network or option errors.

## Examples

```sh
nc -l -p 8080
nc 127.0.0.1 8080
```

## See Also

- [ping](ping.md)
- [Networking and OpenSSH](../administration/networking-and-ssh.md)
- [Utilities Reference](index.md)
