# sshd-setup

Initialize OpenSSH host keys and launch `sshd`.

## Synopsis

```sh
sshd-setup
```

## Description

`sshd-setup` prepares `/mnt/etc/ssh`, generates missing host keys with
`ssh-keygen`, writes default configuration if needed, and starts `/boot/sshd`.

## Options

Accepts no command-line options in the current build.

## Operands

`sshd-setup` takes no command-line operands.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Writes setup progress and errors to `stdout` and `stderr`.

## Exit Status

`0` on success. Non-zero if directory creation, key generation, or daemon
startup fails.

## Examples

```sh
/boot/sshd-setup
```

## See Also

- [sshd](sshd.md)
- [ssh-keygen](ssh-keygen.md)
- [Utilities Reference](index.md)
