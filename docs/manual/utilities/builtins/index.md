# Shell Built-In Commands

Built-in commands run directly inside the `sh` process without spawning a child
executable. They control shell variables, job control, working directories,
traps, and execution flow.

## File Naming for Punctuation Built-Ins

When adding a dedicated reference page under `docs/manual/utilities/builtins/`,
use safe lowercase filenames for punctuation commands:

| Command | Reference Page Path |
| --- | --- |
| `.` | `docs/manual/utilities/builtins/dot.md` |
| `:` | `docs/manual/utilities/builtins/colon.md` |
| Named (`alias`, `cd`, ...) | `docs/manual/utilities/builtins/<name>.md` |

Each built-in page follows the standard template in the [Utilities
Reference](../index.md) and adds an entry to this index.

## See Also

- [sh](../sh.md)
- [Utilities Reference](../index.md)
