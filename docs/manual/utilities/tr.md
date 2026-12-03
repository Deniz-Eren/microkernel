# tr

Translate, squeeze, or delete characters from standard input.

## Synopsis

```sh
tr [-c | -C] [-s] string1 string2
tr [-c | -C] -d [-s] string1 [string2]
```

## Description

`tr` copies `stdin` to `stdout` while translating characters in `string1` to
`string2`, deleting characters (`-d`), or squeezing repeated characters (`-s`).

## Options

| Option | Behavior |
| --- | --- |
| `-c / -C` | Use the complement of `string1` |
| `-d` | Delete characters matching `string1` |
| `-s` | Replace runs of repeated characters with a single occurrence |

## Operands

`string1` and `string2` define character sets, ranges (`a-z`), and classes
(`[:upper:]`, `[:lower:]`, `[:digit:]`).

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Reads from `stdin` and writes transformed bytes to `stdout`.

## Exit Status

`0` on success. Non-zero on invalid options or set specifications.

## Examples

```sh
echo hello | tr 'a-z' 'A-Z'
echo 'a   b' | tr -s ' '
```

## See Also

- [sed](sed.md)
- [cut](cut.md)
- [Utilities Reference](index.md)
