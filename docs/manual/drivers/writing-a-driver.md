# Writing a Ring 3 Device Driver

Follow this pattern to build a new Ring 3 hardware driver server.

## Step 1: Create a Channel and Attach Hardware

1. Create an IPC channel with `CreateChannel()`.
2. Map device MMIO registers with `VMMapMMIO(phys_base, size, 0)`.
3. Allocate any DMA descriptor rings with `DMAAlloc(size, &phys_addr)`.
4. Bind hardware interrupts with `AttachIntrEvent(irq, chanid, PULSE_CODE_IRQ,
   irq)`.

```{note}
On `arm64` (BCM2711), GIC-400 interrupt IDs follow `INTID = 32 + SPI`. Check the
BCM2711 peripheral manual before attaching an SPI number.
```

## Step 2: Register the Service Name

Connect to `sysproc` (`OpenConnection(1, 1)`) and send a `name_msg_t` with `type
= NAME_MSG_ATTACH`, `chanid`, and your device path (for example `/dev/mydev`).

## Step 3: Serve Requests and IRQ Pulses

Run a single `ReceiveMsg()` loop that handles both client requests (`msgid > 0`)
and hardware IRQ pulses (`msgid == 0`):

```c
ipc_recv_info_t info;
for (;;) {
    long msgid = ReceiveMsg(chanid, &buf, sizeof(buf), &info);
    if (msgid == 0) {
        handle_device_irq();
        IntrUnmask(irq);
        continue;
    }
    if (msgid > 0) {
        handle_client_request(msgid, &buf, &info);
    }
}
```

## See Also

- [Ring 3 Driver Model](driver-model.md)
- [Processes, IPC Servers, and Reserved
  IDs](../programming/processes-and-ipc.md)
- [Memory, Signal, Clock, and Hardware System
  Calls](../programming/syscalls/memory-and-io.md)
