# ssh-keygen

Generate and manage OpenSSH authentication keys.

## Synopsis

```sh
ssh-keygen [-t type] [-f output_keyfile] [-N passphrase] [-q] [options...]
```

## Description

`ssh-keygen` is the dynamically linked OpenSSH key management utility built
against `libc.so`, `libcrypto.so.3`, and `libz.so.1`.

## Options

| Option | Behavior |
| --- | --- |
| `-t type` | Select key algorithm (such as `ed25519` or `rsa`) |
| `-f output_keyfile` | Specify path for the generated private key |
| `-N passphrase` | Provide the key passphrase |
| `-q` | Silence progress output |

## Operands

Accepts standard OpenSSH `ssh-keygen` options for key generation, fingerprinting
(`-l`), and public-key extraction (`-y`).

## Environment

Uses standard OpenSSH environment variables when present.

## Input and Output

Writes private and `.pub` key files to disk and status messages to `stdout`.

## Exit Status

`0` on success. Non-zero on key generation or file errors.

## Examples

```sh
ssh-keygen -t ed25519 -N '' -f /tmp/id_ed25519
```

## See Also

- [sshd](sshd.md)
- [sshd-setup](sshd-setup.md)
- [Utilities Reference](index.md)
