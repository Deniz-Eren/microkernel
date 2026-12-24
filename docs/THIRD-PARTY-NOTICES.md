## Purpose

Record the third-party open-source software, files, snippets, and libraries that
`microkernel` uses. Give the license attribution and the compliance notices.

## Structure

Make one section for each third-party component. Each section gives the source,
the license, and the function of the component in the project.

## Format Rules

- For Section 2 dependencies, build tools, and `FetchContent` ports, write a
  short summary (`Function`, `Source`, and `License`) with no `License Notice`
  block.
- Put a `License Notice` block only in Section 1 when a copied file or snippet
  must keep the full license text.
- Keep these entries accurate. Add an entry when you add a third-party
  component.

---

This document records the third-party open-source software, files, snippets, and
libraries that this project uses. We give thanks to the open-source community
for its work.

The notices, terms, and copyright lines that follow give the attribution for
their open-source licenses. These licenses apply only to the third-party files
and dependencies in this document. They do not change the primary license of
this project. The primary license is in [LICENSE.md](../LICENSE.md).

## 1. Copied files and snippets

### conventionalcommits.org
* **Component(s) Used:** [COMMITS.md](skills/git/references/COMMITS.md)
* **Source:** [conventionalcommits.org (v1.0.0)][cc-src]
* **Source License:** MIT License

#### License Notice

```text
MIT License

Copyright (c) 2018 Conventional Changelog

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

### agentskills
* **Component(s) Used:** [SKILLS.mdx](skills/create-skill/references/SKILLS.mdx)
* **Source:** [github.com/agentskills/agentskills][agentskills-src]
* **Source License:** Apache License 2.0. The full license text is in the
  agentskills repository at the source link above.

### Semantic Versioning 2.0.0
* **Component(s) Used:** [semver.md](skills/git/references/semver.md)
* **Source:** [github.com/semver/semver.md][semver-src]
* **Source License:** Creative Commons Attribution 3.0 Unported (CC BY 3.0). The
  full license text is at [creativecommons.org/licenses/by/3.0][cc-by-3].

### keepachangelog.com
* **Component(s) Used:**
  [skills/keepachangelog/SKILL.md](skills/keepachangelog/SKILL.md)
* **Source:** [keepachangelog.com](https://keepachangelog.com)
* **Remark:** The skill gives the Keep a Changelog format in new words. It
  contains no text copied from the source.

### External hardware and bus specifications
* **Component(s) Used:** `docs/skills/arm64-bcm2711-hw/` and
  `docs/skills/usb-device-host/`
* **Source:** External standards and hardware manuals published by Arm Limited,
  Raspberry Pi Ltd, USB Implementers Forum, Inc., Synopsys, Inc., and Intel
  Corporation.
* **Remark:** These skills give original checklists, canonical URL maps, and
  factual identifier indexes. They contain no text copied from the cited
  specifications. All cited external specifications remain the copyrighted
  property of their respective publishers under their own terms.

## 2. Dependencies and build tools

### LLVM and Clang
* **Function:** C/ASM target compiler, linker (`ld.lld`), and executable tools.
  The build passes Clang freestanding headers via `-isystem` without copying
  them into `sysroot/usr/include`. The container image also builds LLVM
  `compiler-rt` (`14.0.6`) bare-metal builtins
  (`libclang_rt.builtins-aarch64.a`) for `aarch64-unknown-none-elf`, which is
  packaged in `microkernel-dev-arm64`.
* **Source:** [llvm.org](https://llvm.org)
* **License:** Apache License 2.0 with LLVM license clauses. Refer to the
  license texts in the LLVM repository:
  [LICENSE.TXT](https://github.com/llvm/llvm-project/blob/main/LICENSE.TXT).

### GNU GRUB
* **Function:** Bootloader. `grub-mkrescue` makes the bootable ISO in build step
  4.
* **Source:** [gnu.org/software/grub](https://www.gnu.org/software/grub)
* **License:** `GPL-3.0-or-later`. Used as a build tool. GRUB code is not part
  of the kernel or the user executables.

### QEMU
* **Function:** Machine emulator. The test harness boots the ISO headless in
  QEMU and examines the serial output. The container image also builds a minimal
  upstream `aarch64-softmmu` QEMU (version `11.2.0-rc2`) for the arm64 `raspi4b`
  boot tests because the Debian package has no `raspi4b` machine.
* **Source:** [qemu.org](https://www.qemu.org)
* **License:** `GPL-2.0-or-later`. Used as a test tool at development time.

### libslirp
* **Function:** User-mode network backend library. The container image builds
  libslirp (version `4.9.0`) from source and links it into the arm64 QEMU build.
  The arm64 network transport tests then use SLIRP user networking with
  `hostfwd`.
* **Source:**
  [gitlab.freedesktop.org/slirp/libslirp](https://gitlab.freedesktop.org/slirp)
* **License:** `BSD-3-Clause`. Used as a test tool at development time.

### Doxygen
* **Function:** Generates source HTML in `build/docs/doxygen/html/`, the
  `build/docs/doxygen/doxygen.tag` tagfile, and the
  `build/docs/doxygen-links.json` source link map for Sphinx and AIR links.
* **Source:** [doxygen.nl](https://www.doxygen.nl)
* **License:** `GPL-2.0`. Used as a build tool at development time.

### Graphviz
* **Function:** `dot` layout engine for Sphinx Graphviz diagrams and optional
  Doxygen diagrams.
* **Source:** [graphviz.org](https://graphviz.org)
* **License:** `EPL-1.0`. Used as a build tool at development time.

### Lean 4 (4.36.0)
* **Function:** Theorem prover and Lake build tool used for offline formal
  specifications, design models, and proofs in `formal/` (`Containerfile`
  downloads `lean-4.36.0-linux.tar.zst`, SHA-256
  `2b7ab1ed8b92d2e6abfaf41344823b510064dbc9c0260cac73eb496ab2dea6eb`).
* **Source:** [lean-lang.org][lean4-src]
* **License:** Apache-2.0. Used as a verification tool at development time.
### Debian bookworm-slim
* **Function:** Base image of the build container (`Containerfile`).
* **Source:** [debian.org](https://www.debian.org)
* **License:** The Debian system and its packages have their own licenses
  (mostly GPL-family and permissive licenses). Refer to
  `/usr/share/doc/*/copyright` in the image.

### Podman
* **Function:** Container runtime that operates the development environment on
  the host.
* **Source:** [podman.io](https://podman.io)
* **License:** Apache-2.0. Used as a host tool at development time.

### Mermaid.js
* **Function:** Client-side diagram renderer for `mermaid` fences in the Sphinx
  HTML output (loaded through jsDelivr CDN with plain-text `<pre>` when
  offline).
* **Source:** [mermaid.js.org](https://mermaid.js.org)
* **License:** MIT License.

### posix-issue8-os-dev manifest
* **Component(s) Used:** `tests/posix/issue8-manifest.tsv` (factual index of
  IEEE Std 1003.1-2024 identifier names, option markers, and URLs with no
  specification prose).
* **Source:** `posix-issue8-os-dev` skill (`references/issue8-manifest.tsv`).
* **License:** MIT License. Copyright (c) 2026 Deniz Eren.

### OpenSSH Portable (9.9p2)
* **Function:** Ring 3 SSH server (`sshd`, `sshd-session`) and key generator
  (`ssh-keygen`). `cmake/openssh.cmake` downloads and compiles it for Ring 3
  during the CMake build (SHA-256
  `91aadb603e08cc285eddf965e1199d02585fa94d994d6cae5b41e1721e215673`). This
  repository does not keep upstream source files.
* **Source:** [openssh.com][openssh-src]
* **License:** BSD and ISC licenses (with public-domain cryptography components
  recorded in the upstream `LICENCE` file of OpenSSH Portable).

### zlib (1.3.1)
* **Function:** Ring 3 compression library (`libz.a`, `<zlib.h>`, `<zconf.h>`).
  `cmake/zlib.cmake` downloads and compiles it for Ring 3 into the sysroot
  during the CMake build (SHA-256
  `9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23`). This
  repository does not keep upstream source files.
* **Source:** [zlib.net][zlib-src]
* **License:** zlib License (Jean-loup Gailly and Mark Adler).

### OpenSSL (3.0.15)
* **Function:** Ring 3 cryptography and TLS library (`libcrypto.a`, `libssl.a`,
  and `<openssl/*.h>`). `cmake/openssl.cmake` downloads and compiles it for Ring
  3 into the sysroot during the CMake build (SHA-256
  `23c666d0edf20f14249b3d8f0368acaee9ab585b09e1de82107c66e1f3ec9533`). This
  repository does not keep upstream source files.
* **Source:** [openssl.org][openssl-src]
* **License:** Apache License 2.0.

### IANA tzcode and tzdata (2025b)
* **Function:** Ring 3 time zone tools (`zic`, `zdump`, and `tzselect`) and time
  zone source/table files (`etcetera`, `australasia`, `iso3166.tab`,
  `zone1970.tab`). `cmake/tzcode.cmake` downloads and compiles `tzcode` (SHA-256
  `05f8fedb3525ee70d49c87d3fae78a8a0dbae4fe87aa565c65cda9948ae135ec`) and
  `tzdata` (SHA-256
  `11810413345fc7805017e27ea9fa4885fd74cd61b2911711ad038f5d28d71474`) during the
  CMake build. This repository does not keep upstream source files.
* **Source:** [tzcode 2025b][tzcode-src] and [tzdata 2025b][tzdata-src]
* **License:** Public domain.

### libarchive (3.8.2)
* **Function:** Ring 3 `tar` utility (`/usr/bin/tar`, the `bsdtar` front end).
  `cmake/tar.cmake` downloads and compiles it for Ring 3 with
  `cmake/tar_config.h` during the CMake build (SHA-256
  `5f2d3c2fde8dc44583a61165549dc50ba8a37c5947c90fc02c8e5ce7f1cfb80d`). This
  repository does not keep upstream source files.
* **Source:** [libarchive 3.8.2][libarchive-src]
* **License:** BSD 2-Clause-style license (copyright Tim Kientzle and
  contributors). Individual files carry 3-clause UC Regents, public-domain, or
  CC0 or Apache 2.0 statements as recorded in the upstream `COPYING` file.

#### License Notice

```text
Copyright (c) 2003-2018 <author(s)>
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:
1. Redistributions of source code must retain the above copyright
   notice, this list of conditions and the following disclaimer
   in this position and unchanged.
2. Redistributions in binary form must reproduce the above copyright
   notice, this list of conditions and the following disclaimer in the
   documentation and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE AUTHOR(S) ``AS IS'' AND ANY EXPRESS OR
IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
IN NO EVENT SHALL THE AUTHOR(S) BE LIABLE FOR ANY DIRECT, INDIRECT,
INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

## 3. Trademarks

* POSIX® is a registered trademark of the Institute of Electrical and Electronic
  Engineers, Inc.
* Arm® and Cortex® are registered trademarks of Arm Limited (or its subsidiaries
  or affiliates) in the US and/or elsewhere.
* Raspberry Pi® is a registered trademark of Raspberry Pi Ltd.
* Broadcom® is a registered trademark of Broadcom Inc.
* PCIe® is a registered trademark of PCI-SIG.
* USB® is a registered trademark of USB Implementers Forum, Inc.
* Synopsys® and DesignWare® are registered trademarks of Synopsys, Inc.
* Intel® is a registered trademark of Intel Corporation.
* This project operates independently, targets interfaces from POSIX.1-2024
  (IEEE Std 1003.1-2024 / ISO/IEC/IEEE 9945:2026), and makes no claim of
  official certification or vendor endorsement.

[cc-src]: https://www.conventionalcommits.org/en/v1.0.0/
[agentskills-src]:
  https://github.com/agentskills/agentskills/blob/main/docs/specification.mdx
[semver-src]: https://github.com/semver/semver.md/blob/master/semver.md
[cc-by-3]: https://creativecommons.org/licenses/by/3.0/legalcode
[openssh-src]:
  https://cdn.openbsd.org/pub/OpenBSD/OpenSSH/portable/openssh-9.9p2.tar.gz
[zlib-src]:
  https://github.com/madler/zlib/releases/download/v1.3.1/zlib-1.3.1.tar.gz
[openssl-src]:
  https://www.openssl.org/source/openssl-3.0.15.tar.gz
[tzcode-src]:
  https://data.iana.org/time-zones/releases/tzcode2025b.tar.gz
[tzdata-src]:
  https://data.iana.org/time-zones/releases/tzdata2025b.tar.gz
[libarchive-src]: https://libarchive.org/downloads/libarchive-3.8.2.tar.gz
[lean4-src]: https://github.com/leanprover/lean4/releases/tag/v4.36.0
