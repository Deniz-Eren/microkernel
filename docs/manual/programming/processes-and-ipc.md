# Processes, IPC Servers, and Reserved IDs

User programs can run as standard POSIX processes (`fork`, `execve`, `waitpid`)
or as native Ring 3 IPC servers registered through `sysproc`.

## Reserved IDs and Limits

| Identifier | Value | Meaning |
| --- | --- | --- |
| `PID 1`, `ch 1` | Reserved | `sysproc` registry (`OpenConnection(1, 1)`) |
| `msgid == 0` | Reserved | 8-byte pulse (`ipc_pulse_t`), no reply |
| `msgid > 0` | Dynamic | Active client request awaiting `ReplyMsg()` |
| `PULSE_CODE_IRQ` | `0x100` | Kernel hardware IRQ pulse code |
| `NAME_MAX_PATH` | `60` | Max null-terminated service path length |
| `NAME_TABLE_MAX` | `16` | Max registered paths in `sysproc` |
| `IPC_IOV_MAX` | `16` | Max `ipc_iov_t` segments per vector call |

```{warning}
Never assume fixed PIDs or channel IDs for any service except `sysproc` (PID 1,
channel 1). Always query `sysproc` with `NAME_MSG_QUERY` to discover server
endpoints.
```

## Registering an IPC Server

```c
#include <string.h>
#include <sys/ipc.h>

int chanid = (int)CreateChannel();
int ns = (int)OpenConnection(1, 1);

name_msg_t req = {0};
name_reply_t rep = {0};
req.type = NAME_MSG_ATTACH;
req.chanid = (uint32_t)chanid;
strlcpy(req.path, "/dev/example", sizeof(req.path));

SendMsg(ns, &req, sizeof(req), &rep, sizeof(rep));
CloseConnection(ns);
```

`sysproc` returns `rep.err == 0` on success, `1` if the table is full, or `2` if
a `NAME_MSG_QUERY` path is not registered.

## Querying and Calling a Server

1. Connect to `sysproc` with `OpenConnection(1, 1)`.
2. Send `name_msg_t` with `type = NAME_MSG_QUERY` and the target path.
3. Connect to the returned `(rep.pid, rep.chanid)` with `OpenConnection()`.
4. Exchange messages with `SendMsg()` and close the handle with
   `CloseConnection()`.

## See Also

- [Synchronous IPC and Channels](../architecture/ipc.md)
- [Writing a Ring 3 Device Driver](../drivers/writing-a-driver.md)
- [Process, Thread, and IPC System Calls](syscalls/process-and-ipc.md)
