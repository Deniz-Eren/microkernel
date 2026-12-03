# ed

Interactive and scriptable line-oriented text editor.

## Synopsis

```sh
ed [-p prompt] [-s] [file]
```

## Description

`ed` edits text buffers line by line using address ranges, regular expressions,
substitution (`s`), global (`g`/`v`), append (`a`/`i`/`c`), read (`r`), and
write (`w`) commands.

## Options

| Option | Behavior |
| --- | --- |
| `-p prompt` | Set the interactive command prompt string |
| `-s` | Suppress byte counts and diagnostic prompts |

## Operands

`file` optionally names the initial file to load into the buffer.

## Environment

Uses no custom environment variables in the current build.

## Input and Output

Reads editor commands from `stdin`. Writes output lines and byte counts to
`stdout`.

## Exit Status

`0` on clean exit. Non-zero on command or file errors.

## Examples

```sh
ed -s /tmp/notes.txt
```

## See Also

- [sed](sed.md)
- [diff](diff.md)
- [Utilities Reference](index.md)
