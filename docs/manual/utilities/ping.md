# ping

Send ICMP echo requests over `/dev/net`.

## Synopsis

```sh
ping [-c count] [-W timeout] host
```

## Description

`ping` sends ICMPv4 or ICMPv6 echo requests through `netserv` (`/dev/net`) and
reports round-trip replies and packet loss.

## Options

| Option | Behavior |
| --- | --- |
| `-c count` | Stop after sending `count` echo requests |
| `-W timeout` | Wait up to `timeout` seconds for each reply |

## Operands

`host` is the IP address or hostname to probe.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes per-packet reply lines and summary statistics to `stdout`.

## Exit Status

`0` if at least one reply arrived. Non-zero if all probes timed out or failed.

## Examples

```sh
ping -c 3 127.0.0.1
```

## See Also

- [nc](nc.md)
- [Networking and OpenSSH](../administration/networking-and-ssh.md)
- [Utilities Reference](index.md)
