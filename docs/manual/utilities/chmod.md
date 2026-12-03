# chmod

Change file mode permission bits.

## Synopsis

```sh
chmod [-R] [--] mode file...
```

## Description

`chmod` updates permission bits on each file using octal modes (such as `0755`)
or symbolic clauses (such as `u+x,go-w`).

## Options

| Option | Behavior |
| --- | --- |
| `-R` | Apply mode changes recursively to directories |
| `--` | End option processing |

## Operands

`mode` is an octal or symbolic permission specification. `file` lists one or
more target paths.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Produces no `stdout` output on success. Writes error messages to `stderr`.

## Exit Status

`0` on success. Non-zero on invalid mode syntax or permission errors.

## Examples

```sh
chmod 0755 /tmp/script.sh
chmod u+x /tmp/script.sh
```

## See Also

- [chown](chown.md)
- [chgrp](chgrp.md)
- [Utilities Reference](index.md)
