# Ring 3 Driver Model (MMIO, DMA, and IRQs)

No hardware device driver lives in Ring 0 (`kernel/`). Instead, the kernel
grants privileged hardware mechanisms only to authorized Ring 3 processes that
hold `CAP_SYS_INTR`.

## Driver Primitives (`<sys/intr.h>`)

| Primitive | Purpose |
| --- | --- |
| `AttachIntrEvent(...)` | Bind a hardware IRQ line to a channel pulse |
| `IntrUnmask(irq)` | Unmask the IRQ after device acknowledgment |
| `VMMapMMIO(pa, len, f)` | Map MMIO registers as uncached device memory |
| `DMAAlloc(len, &pa)` | Allocate contiguous DMA memory with physical address |
| `PCIConfigRead32/Write32` | Read or write 32-bit PCI config registers |
| `IOPLSet(level)` | Grant `x86-64` port I/O privilege when needed |

## Interrupt Pulse Lifecycle

1. The driver calls `AttachIntrEvent()` with `PULSE_CODE_IRQ` (`0x100`).
2. When the device raises an IRQ, Ring 0 masks the hardware line and sends a
   non-blocking `ipc_pulse_t` to the driver channel.
3. The driver wakes from `ReceiveMsg()` (`msgid == 0`), clears the hardware
   interrupt status register, and calls `IntrUnmask(irq)`.

## Architecture Separation

Keep protocol logic portable in `servers/<driver>/` and place hardware register
backends under `servers/<driver>/arch/x86-64/` and
`servers/<driver>/arch/arm64/`.

## See Also

- [Standard Devices](devices.md)
- [Writing a Ring 3 Device Driver](writing-a-driver.md)
- [Privilege Model and Capabilities](../security/privilege-model.md)
