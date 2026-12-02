# Process, Thread, and IPC System Calls

All numbers below come from `<sys/microkernel.h>`.

## IPC Channels, Connections, and Messages

| Num | Name | Purpose |
| --- | --- | --- |
| `1` | `SYS_CHANNEL_CREATE` | Create server channel (`CreateChannel`) |
| `2` | `SYS_CHANNEL_DESTROY` | Destroy owned channel (`DestroyChannel`) |
| `3` | `SYS_CONNECT_ATTACH` | Open client connection (`OpenConnection`) |
| `4` | `SYS_CONNECT_DETACH` | Close connection (`CloseConnection`) |
| `5` | `SYS_MSG_SENDV` | Synchronous send and wait (`SendMsg`) |
| `6` | `SYS_MSG_RECEIVE` | Receive message or pulse (`ReceiveMsg`) |
| `7` | `SYS_MSG_REPLYV` | Reply and unblock client (`ReplyMsg`) |
| `8` | `SYS_MSG_READV` | Scatter-read from client (`ReadMsgV`) |
| `9` | `SYS_MSG_WRITEV` | Gather-write to reply (`WriteMsgV`) |
| `10` | `SYS_MSG_SEND_PULSE` | Send 8-byte pulse (`SendPulse`) |
| `18` | `SYS_IPC_CLONE_CONNS` | Clone connections into child process |

## Processes, Threads, Scheduling, and Credentials

| Num | Name | Purpose |
| --- | --- | --- |
| `13` | `SYS_PROC_CREATE` | Spawn bootfs executable (`ProcCreate`) |
| `14` | `SYS_PROC_EXIT` | Exit calling process with status |
| `19`–`21` | `THREAD_CREATE`, `GET_CTX`, `RESET` | Manage kernel threads |
| `24,54` | `SCHED_SET_PRIO`, `SCHED_YIELD` | Thread priority and yield |
| `28` | `SYS_PROC_WAIT` | Reap child status (`ProcWait`) |
| `39,40` | `THREAD_SET_FSBASE`, `THREAD_EXIT` | TLS base and thread exit |
| `41` | `SYS_FUTEX` | `FUTEX_WAIT` and `FUTEX_WAKE` |
| `42,43` | `SYS_PROC_FORK`, `PROC_EXECVE` | COW fork and ELF exec |
| `44,45,57` | `GETPID`, `GETPPID`, `PGID` | Process, group, session IDs |
| `55,62,63` | `TIMES`, `CRED`, `RLIMIT` | CPU times, credentials, limits |

## See Also

- [Memory, Signal, Clock, and Hardware System Calls](memory-and-io.md)
- [Processes, IPC Servers, and Reserved IDs](../processes-and-ipc.md)
