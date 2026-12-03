# hash

Shell regular built-in command. Display or clear the shell command path cache.

## Synopsis

```sh
hash [-r] [utility...]
```

## Description

`hash` caches resolved `$PATH` locations for utilities, displays cached entries,
or clears the cache with `-r`.

## Options

| Option | Behavior |
| --- | --- |
| `-r` | Clear all cached command path entries |

## Operands

`utility` lists command names to resolve and store in the cache.

## Environment

Uses `PATH` to resolve utilities.

## Input and Output

Writes cached paths to `stdout` when called with no operands.

## Exit Status

`0` on success. Non-zero if a named utility is not found.

## Examples

```sh
hash ls
hash -r
```

## See Also

- [Shell Built-In Commands](index.md)
- [sh](../sh.md)
