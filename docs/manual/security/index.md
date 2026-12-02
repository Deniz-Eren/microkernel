# Security Guide

This section describes the security boundaries of `microkernel`, including Ring
0/3 isolation, hardware capability checks, `W^X` memory protection, and service
hardening practices.

- [Ring 0/3 Boundary and Capabilities](privilege-model.md): Microkernel attack
  surface reduction and `CAP_SYS_INTR` checks.
- [W^X Enforcement and Address-Space Isolation](memory-protection.md): Hardware
  NX/PXN/UXN rules, user-pointer validation, and copy-on-write safety.
- [Service Isolation, SSH Keys, and Auditing](hardening.md): Operational
  hardening for Ring 3 servers and OpenSSH deployments.

```{toctree}
:maxdepth: 2

privilege-model
memory-protection
hardening
```
