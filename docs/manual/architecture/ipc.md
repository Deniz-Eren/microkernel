# Synchronous IPC and Channels

Processes communicate through kernel-mediated channels and connections defined
in `<sys/ipc.h>`.

## Communication Model

1. A server creates a channel with `CreateChannel()` and receives a channel ID.
2. A client attaches to `(pid, chanid)` with `OpenConnection()` and receives a
   connection ID (`connid`).
3. The client calls `SendMsg()` and blocks until the server replies.
4. The server calls `ReceiveMsg()`, processes the request, and calls
   `ReplyMsg()` to unblock the client.

```mermaid
flowchart TD
    C["Client Process"]
    K["Ring 0 IPC Core"]
    S["Server Process (chanid)"]

    C -->|"SendMsg(connid, smsg, rmsg)"| K
    K -->|"Wake server + copy request"| S
    S -->|"ReadMsgV / WriteMsgV (optional)"| K
    S -->|"ReplyMsg(msgid, rmsg)"| K
    K -->|"Copy reply + unblock client"| C
```

## Scatter-Gather Copies and Pulses

- **Scatter-gather IOVs:** Servers use `ReadMsgV()` and `WriteMsgV()` with up to
  `IPC_IOV_MAX` (`16`) `ipc_iov_t` segments. These calls copy large payloads
  directly between client and server memory without staging buffers.
- **Asynchronous pulses:** `SendPulse()` delivers an 8-byte `ipc_pulse_t`
  (`code`, `value`) without blocking the sender. `ReceiveMsg()` reports a pulse
  with `msgid == 0`. Hardware IRQs arrive in Ring 3 drivers as pulses with code
  `PULSE_CODE_IRQ` (`0x100`).
- **Priority inheritance:** While a high-priority client waits for a reply, the
  kernel temporarily raises the receiving server thread to the client priority
  to prevent priority inversion.

## See Also

- [Processes, IPC Servers, and Reserved
  IDs](../programming/processes-and-ipc.md)
- [Process, Thread, and IPC System
  Calls](../programming/syscalls/process-and-ipc.md)
