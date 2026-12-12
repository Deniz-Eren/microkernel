##
# @file     test_deb_sdk.py
# @brief    End-to-end verification of microkernel-dev Debian SDK packages
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Verify microkernel-dev DEB packaging and out-of-tree Ring 3 server builds."""

# need:: VER_LIBC_0077

from __future__ import annotations

import argparse
import os
import shlex
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

_BUILD_DIR = Path("build/x86-64")
_ARCH = "x86-64"
_VERSION = "0.1.0"
_ELF_MACHINE = "Advanced Micro Devices X86-64"
_READELF = "llvm-readelf"

_FORBIDDEN_CLANG_HEADERS = (
    "stddef.h",
    "stdint.h",
    "stdarg.h",
    "stdbool.h",
    "immintrin.h",
    "arm_neon.h",
)


def _run(cmd: list[str], env: dict[str, str] | None = None) -> str:
    proc = subprocess.run(cmd, capture_output=True, text=True, env=env)
    if proc.returncode != 0:
        raise AssertionError(
            f"Command failed (rc={proc.returncode}): {' '.join(cmd)}\n"
            f"stdout:\n{proc.stdout}\nstderr:\n{proc.stderr}"
        )
    return proc.stdout


def _check_wx_segments(readelf_out: str, label: str) -> None:
    load_lines = [
        line.strip()
        for line in readelf_out.splitlines()
        if line.strip().startswith("LOAD ")
    ]
    if len(load_lines) < 2:
        raise AssertionError(f"{label}: expected >= 2 PT_LOAD segments")
    for line in load_lines:
        if "RWE" in line or "WE " in line:
            raise AssertionError(f"{label}: W^X violation in segment: {line}")
        if _ELF_MACHINE == "AArch64" and not line.endswith("0x1000"):
            raise AssertionError(
                f"{label}: arm64 PT_LOAD alignment != 0x1000: {line}"
            )


def _verify_symlink_chain(
    lib_dir: Path, base: str, version: str
) -> None:
    maj, minor, _patch = version.split(".")
    full = lib_dir / f"{base}.{version}"
    minor_l = lib_dir / f"{base}.{maj}.{minor}"
    major_l = lib_dir / f"{base}.{maj}"
    raw_l = lib_dir / base
    if not (full.is_file() and not full.is_symlink()):
        raise AssertionError(f"missing versioned library file {full}")
    if minor_l.readlink() != Path(f"{base}.{version}"):
        raise AssertionError(f"bad minor symlink {minor_l}")
    if major_l.readlink() != Path(f"{base}.{maj}.{minor}"):
        raise AssertionError(f"bad major symlink {major_l}")
    if raw_l.readlink() != Path(f"{base}.{maj}"):
        raise AssertionError(f"bad raw symlink {raw_l}")


class DebSdkPackagingTests(unittest.TestCase):
    """Build DEB packages via CPack and compile out-of-tree Ring 3 targets."""

    def test_deb_packaging_and_out_of_tree_builds(self) -> None:
        maj = _VERSION.split(".")[0]
        libc_soname = f"libc.so.{maj}"
        cpack_cfg = _BUILD_DIR / "CPackConfig.cmake"
        self.assertTrue(cpack_cfg.is_file(), f"missing {cpack_cfg}")

        with tempfile.TemporaryDirectory(prefix="mk_sdk_test_") as tmp:
            tmp_path = Path(tmp)
            pkg_dir = tmp_path / "packages"
            pkg_dir.mkdir()

            subprocess.run(
                [
                    "cpack",
                    "-G",
                    "DEB",
                    "--config",
                    str(cpack_cfg),
                    "-B",
                    str(pkg_dir),
                ],
                check=True,
                capture_output=True,
                text=True,
            )

            dev_deb = pkg_dir / f"microkernel-dev-{_ARCH}_{_VERSION}_all.deb"
            ports_deb = (
                pkg_dir / f"microkernel-ports-dev-{_ARCH}_{_VERSION}_all.deb"
            )
            self.assertTrue(dev_deb.is_file(), f"missing {dev_deb}")
            self.assertTrue(ports_deb.is_file(), f"missing {ports_deb}")

            # Verify Debian control metadata on core and ports packages.
            dev_info = subprocess.check_output(
                ["dpkg-deb", "-I", str(dev_deb)], text=True
            )
            self.assertIn(f"Package: microkernel-dev-{_ARCH}", dev_info)
            self.assertIn(f"Version: {_VERSION}", dev_info)
            self.assertIn("Architecture: all", dev_info)
            self.assertIn("Depends: clang, lld, llvm", dev_info)

            ports_info = subprocess.check_output(
                ["dpkg-deb", "-I", str(ports_deb)], text=True
            )
            self.assertIn(
                f"Package: microkernel-ports-dev-{_ARCH}", ports_info
            )
            self.assertIn("Architecture: all", ports_info)
            self.assertIn(
                f"Depends: microkernel-dev-{_ARCH} (= {_VERSION})", ports_info
            )

            # Extract core SDK into an isolated staging root outside the repo.
            stage = tmp_path / "stage"
            stage.mkdir()
            subprocess.run(
                ["dpkg-deb", "-x", str(dev_deb), str(stage)],
                check=True,
                capture_output=True,
                text=True,
            )

            sdk_root = stage / "usr" / "lib" / "microkernel" / _ARCH
            sysroot = sdk_root / "sysroot"
            inc_dir = sysroot / "usr" / "include"
            lib_dir = sysroot / "usr" / "lib"
            doc_dir = (
                stage / "usr" / "share" / "doc" / f"microkernel-dev-{_ARCH}"
            )

            # Core SDK must have UAPI + POSIX headers and zero Clang/port leaks.
            for hdr in (
                "sys/microkernel.h",
                "sys/ipc.h",
                "sys/intr.h",
                "sys/vm.h",
                "sys/arch/syscall.h",
                "sys/arch/cpu.h",
                "stdio.h",
                "pthread.h",
            ):
                self.assertTrue((inc_dir / hdr).is_file(), f"missing {hdr}")

            build_sysroot_inc = _BUILD_DIR / "sysroot" / "usr" / "include"
            for forbidden in _FORBIDDEN_CLANG_HEADERS:
                self.assertFalse(
                    (inc_dir / forbidden).exists(),
                    f"Clang internal header leaked into DEB: {forbidden}",
                )
                self.assertFalse(
                    (build_sysroot_inc / forbidden).exists(),
                    f"Clang header leaked into build sysroot: {forbidden}",
                )
            self.assertFalse(
                (inc_dir / "zlib.h").exists(),
                "zlib.h leaked into core microkernel-dev package",
            )
            self.assertFalse(
                (inc_dir / "openssl").exists(),
                "openssl/ leaked into core microkernel-dev package",
            )

            # Verify user manual and DEP-5 copyright under /usr/share/doc/.
            self.assertTrue(
                (doc_dir / "manual" / "index.md").is_file(),
                "missing user manual in /usr/share/doc/",
            )
            dev_copy = (doc_dir / "copyright").read_text(encoding="utf-8")
            self.assertIn("License: MIT", dev_copy)
            if _ARCH == "arm64":
                self.assertIn("Apache-2.0 WITH LLVM-exception", dev_copy)

            # Verify full versioned symlink chains for libc.a and libc.so.
            _verify_symlink_chain(lib_dir, "libc.a", _VERSION)
            _verify_symlink_chain(lib_dir, "libc.so", _VERSION)
            self.assertTrue((lib_dir / "crt0.o").is_file())
            self.assertTrue((lib_dir / "user.ld").is_file())
            self.assertTrue((lib_dir / "user-dyn.ld").is_file())

            # 1. Out-of-tree CMake build of packaged example server + shared
            #    lib.
            proj_src = tmp_path / "example_proj"
            shutil.copytree(doc_dir / "examples" / "echo-server", proj_src)
            (proj_src / "helper.c").write_text(
                "int mk_sdk_helper2(int x);\n"
                "int mk_sdk_helper(int x) { return mk_sdk_helper2(x) + 41; }\n",
                encoding="utf-8",
            )
            (proj_src / "helper2.c").write_text(
                "int mk_sdk_helper2(int x) { return x * 2; }\n"
                "unsigned long mk_u128(unsigned long a, unsigned long b) {\n"
                "    unsigned __int128 x = ((unsigned __int128)a << 64) | b;\n"
                "    unsigned __int128 y = (unsigned __int128)b + 3u;\n"
                "    long double ld = (long double)a + (long double)b;\n"
                "    return (unsigned long)(x / y) + (unsigned long)ld;\n"
                "}\n",
                encoding="utf-8",
            )
            with (proj_src / "CMakeLists.txt").open("a", encoding="utf-8") as f:
                f.write(
                    "\nmicrokernel_add_shared_library(\n"
                    "    sdkhelper SONAME libsdkhelper.so.1 VERSION 1.2.3\n"
                    "    SOURCES helper.c helper2.c\n"
                    ")\n"
                )
            proj_bld = tmp_path / "example_build"
            toolchain = (
                sdk_root
                / "cmake"
                / "Microkernel"
                / "MicrokernelToolchain.cmake"
            )
            _run(
                [
                    "cmake",
                    "-S",
                    str(proj_src),
                    "-B",
                    str(proj_bld),
                    "-G",
                    "Ninja",
                    f"-DCMAKE_TOOLCHAIN_FILE={toolchain}",
                ]
            )
            _run(["cmake", "--build", str(proj_bld)])

            static_bin = proj_bld / "example_echo_server"
            dyn_bin = proj_bld / "example_echo_dyn"
            self.assertTrue(static_bin.is_file())
            self.assertTrue(dyn_bin.is_file())
            _verify_symlink_chain(proj_bld, "libsdkhelper.so", "1.2.3")

            static_elf = subprocess.check_output(
                [_READELF, "-h", "-l", str(static_bin)], text=True
            )
            self.assertIn("EXEC", static_elf)
            self.assertIn(_ELF_MACHINE, static_elf)
            self.assertNotIn("INTERP", static_elf)
            _check_wx_segments(static_elf, "cmake static server")

            dyn_elf = subprocess.check_output(
                [_READELF, "-h", "-l", "-d", str(dyn_bin)], text=True
            )
            self.assertIn("DYN", dyn_elf)
            self.assertIn(_ELF_MACHINE, dyn_elf)
            self.assertIn("/boot/ld.so", dyn_elf)
            self.assertIn(f"Shared library: [{libc_soname}]", dyn_elf)
            _check_wx_segments(dyn_elf, "cmake dynamic executable")

            shlib_elf = subprocess.check_output(
                [_READELF, "-h", "-l", "-d", str(proj_bld / "libsdkhelper.so")],
                text=True,
            )
            self.assertIn("DYN", shlib_elf)
            self.assertIn("Library soname: [libsdkhelper.so.1]", shlib_elf)
            self.assertIn(f"Shared library: [{libc_soname}]", shlib_elf)
            _check_wx_segments(shlib_elf, "cmake shared library")

            # 2. Out-of-tree build via relocatable microkernel-<arch>-cc wrapper
            #    (-c, static, --dynamic, --shared) and zero TMPDIR leak check.
            cc_wrapper = stage / "usr" / "bin" / f"microkernel-{_ARCH}-cc"
            self.assertTrue(cc_wrapper.is_file())
            cc_tmp = tmp_path / "cc_tmpdir"
            cc_tmp.mkdir()
            cc_env = dict(os.environ, TMPDIR=str(cc_tmp))

            cc_obj = tmp_path / "cc_main.o"
            cc_static = tmp_path / "cc_echo_static"
            cc_dyn = tmp_path / "cc_echo_dyn"
            cc_shlib = tmp_path / "libcchelper.so.1"
            _run(
                [
                    str(cc_wrapper),
                    "-std=c17",
                    "-O2",
                    "-Wall",
                    "-Wextra",
                    "-Werror",
                    "-c",
                    "-o",
                    str(cc_obj),
                    str(proj_src / "main.c"),
                ],
                env=cc_env,
            )
            self.assertTrue(cc_obj.is_file())
            _run(
                [
                    str(cc_wrapper),
                    "-static",
                    "-std=c17",
                    "-O2",
                    "-Wall",
                    "-Wextra",
                    "-Werror",
                    f"-o{cc_static}",
                    str(proj_src / "main.c"),
                ],
                env=cc_env,
            )
            _run(
                [
                    str(cc_wrapper),
                    "--dynamic",
                    "-std=c17",
                    "-O2",
                    "-Wall",
                    "-Wextra",
                    "-Werror",
                    "-o",
                    str(cc_dyn),
                    str(proj_src / "main.c"),
                ],
                env=cc_env,
            )
            _run(
                [
                    str(cc_wrapper),
                    "--shared",
                    "-soname",
                    "libcchelper.so.1",
                    "-std=c17",
                    "-O2",
                    "-o",
                    str(cc_shlib),
                    str(proj_src / "helper.c"),
                    str(proj_src / "helper2.c"),
                ],
                env=cc_env,
            )
            cc_from_obj = tmp_path / "cc_from_obj"
            _run(
                [
                    str(cc_wrapper),
                    "-static",
                    "-o",
                    str(cc_from_obj),
                    str(cc_obj),
                ],
                env=cc_env,
            )
            self.assertEqual(
                list(cc_tmp.iterdir()),
                [],
                f"microkernel-{_ARCH}-cc leaked temporary files in TMPDIR",
            )
            cc_static_elf = subprocess.check_output(
                [_READELF, "-h", "-l", str(cc_static)], text=True
            )
            self.assertIn("EXEC", cc_static_elf)
            self.assertIn(_ELF_MACHINE, cc_static_elf)
            self.assertNotIn("INTERP", cc_static_elf)
            _check_wx_segments(cc_static_elf, "cc wrapper static binary")

            cc_obj_elf = subprocess.check_output(
                [_READELF, "-h", "-l", str(cc_from_obj)], text=True
            )
            self.assertIn("EXEC", cc_obj_elf)
            self.assertIn(_ELF_MACHINE, cc_obj_elf)
            _check_wx_segments(cc_obj_elf, "cc wrapper precompiled .o link")
            cc_dyn_elf = subprocess.check_output(
                [_READELF, "-h", "-l", "-d", str(cc_dyn)], text=True
            )
            self.assertIn("/boot/ld.so", cc_dyn_elf)
            self.assertIn(f"Shared library: [{libc_soname}]", cc_dyn_elf)
            _check_wx_segments(cc_dyn_elf, "cc wrapper dynamic binary")

            cc_shlib_elf = subprocess.check_output(
                [_READELF, "-h", "-l", "-d", str(cc_shlib)], text=True
            )
            self.assertIn("DYN", cc_shlib_elf)
            self.assertIn("Library soname: [libcchelper.so.1]", cc_shlib_elf)
            self.assertIn(f"Shared library: [{libc_soname}]", cc_shlib_elf)
            _check_wx_segments(cc_shlib_elf, "cc wrapper shared library")

            # 3. Extract ports DEB on top, verify DEP-5 copyright, pkg-config
            #    .pc parsing/compile, and link against zlib + OpenSSL.
            subprocess.run(
                ["dpkg-deb", "-x", str(ports_deb), str(stage)],
                check=True,
                capture_output=True,
                text=True,
            )
            ports_copy = (
                stage
                / "usr"
                / "share"
                / "doc"
                / f"microkernel-ports-dev-{_ARCH}"
                / "copyright"
            ).read_text(encoding="utf-8")
            self.assertIn("License: Zlib", ports_copy)
            self.assertIn("License: Apache-2.0", ports_copy)

            pc_dir = stage / "usr" / "share" / "pkgconfig"
            pc_env = dict(os.environ, PKG_CONFIG_PATH=str(pc_dir))
            pc_prefix = f"--define-variable=prefix={stage / 'usr'}"
            for pc_name in (
                f"microkernel-{_ARCH}",
                f"microkernel-{_ARCH}-zlib",
                f"microkernel-{_ARCH}-openssl",
            ):
                pc_cflags = _run(
                    ["pkg-config", pc_prefix, "--cflags", pc_name], env=pc_env
                )
                pc_libs = _run(
                    ["pkg-config", pc_prefix, "--libs", pc_name], env=pc_env
                )
                self.assertIn(str(inc_dir), pc_cflags)
                self.assertIn(str(lib_dir), pc_libs)

            core_cflags = shlex.split(
                _run(
                    [
                        "pkg-config",
                        pc_prefix,
                        "--cflags",
                        f"microkernel-{_ARCH}",
                    ],
                    env=pc_env,
                )
            )
            pc_obj = tmp_path / "pc_check.o"
            _run(
                [
                    "clang",
                    *core_cflags,
                    "-std=c17",
                    "-c",
                    str(proj_src / "main.c"),
                    "-o",
                    str(pc_obj),
                ]
            )
            self.assertTrue(pc_obj.is_file())
            _verify_symlink_chain(lib_dir, "libz.a", "1.3.1")
            _verify_symlink_chain(lib_dir, "libz.so", "1.3.1")
            _verify_symlink_chain(lib_dir, "libcrypto.a", "3.0.15")
            _verify_symlink_chain(lib_dir, "libcrypto.so", "3.0.15")
            _verify_symlink_chain(lib_dir, "libssl.a", "3.0.15")
            _verify_symlink_chain(lib_dir, "libssl.so", "3.0.15")

            ports_src = tmp_path / "ports_app.c"
            ports_src.write_text(
                "#include <openssl/sha.h>\n"
                "#include <zlib.h>\n"
                "int main(void) {\n"
                "    unsigned char digest[SHA256_DIGEST_LENGTH];\n"
                "    const char *v = zlibVersion();\n"
                "    SHA256((const unsigned char *)v, 1u, digest);\n"
                "    return (int)digest[0];\n"
                "}\n",
                encoding="utf-8",
            )
            ports_bin = tmp_path / "ports_app_dyn"
            _run(
                [
                    str(cc_wrapper),
                    "--dynamic",
                    "-std=c17",
                    "-O2",
                    "-L",
                    str(lib_dir),
                    "-o",
                    str(ports_bin),
                    str(ports_src),
                    "-l",
                    "z",
                    "-l",
                    "crypto",
                ]
            )
            ports_elf = subprocess.check_output(
                [_READELF, "-d", str(ports_bin)], text=True
            )
            self.assertIn("Shared library: [libz.so.1]", ports_elf)
            self.assertIn("Shared library: [libcrypto.so.3]", ports_elf)
            self.assertIn(f"Shared library: [{libc_soname}]", ports_elf)

            # Verify passing a versioned static archive (*.a.<ver>) directly.
            ports_static_src = tmp_path / "ports_zlib_static.c"
            ports_static_src.write_text(
                "#include <zlib.h>\n"
                "int main(void) { return (int)zlibVersion()[0]; }\n",
                encoding="utf-8",
            )
            ports_static_bin = tmp_path / "ports_zlib_static"
            _run(
                [
                    str(cc_wrapper),
                    "-static",
                    "-std=c17",
                    "-O2",
                    "-o",
                    str(ports_static_bin),
                    str(ports_static_src),
                    str(lib_dir / "libz.a.1.3.1"),
                ]
            )
            ports_static_elf = subprocess.check_output(
                [_READELF, "-h", "-l", str(ports_static_bin)], text=True
            )
            self.assertIn("EXEC", ports_static_elf)
            self.assertIn(_ELF_MACHINE, ports_static_elf)
            _check_wx_segments(ports_static_elf, "versioned static libz link")

            # 4. Verify positional link order (-Wl,--whole-archive) and
            #    missing-argument guard in microkernel-<arch>-cc, plus
            #    compiler-rt builtins in pkg-config on arm64.
            if _ARCH == "arm64":
                arm_libs = _run(
                    [
                        "pkg-config",
                        pc_prefix,
                        "--libs",
                        f"microkernel-{_ARCH}",
                    ],
                    env=pc_env,
                )
                self.assertIn("libclang_rt.builtins-aarch64.a", arm_libs)

            wa_c = tmp_path / "wa_sym.c"
            wa_c.write_text(
                "int mk_whole_archive_sentinel(void) { return 77; }\n",
                encoding="utf-8",
            )
            wa_o = tmp_path / "wa_sym.o"
            wa_a = tmp_path / "libwa.a"
            _run(
                [
                    str(cc_wrapper),
                    "-std=c17",
                    "-O2",
                    "-c",
                    "-o",
                    str(wa_o),
                    str(wa_c),
                ]
            )
            _run(["llvm-ar", "rcs", str(wa_a), str(wa_o)])
            wa_bin = tmp_path / "wa_test_bin"
            _run(
                [
                    str(cc_wrapper),
                    "-static",
                    "-std=c17",
                    "-O2",
                    "-o",
                    str(wa_bin),
                    str(ports_static_src),
                    "-Wl,--whole-archive",
                    str(wa_a),
                    "-Wl,--no-whole-archive",
                    str(lib_dir / "libz.a.1.3.1"),
                ]
            )
            wa_syms = subprocess.check_output(
                ["llvm-nm", str(wa_bin)], text=True
            )
            self.assertIn(
                "mk_whole_archive_sentinel",
                wa_syms,
                "positional -Wl,--whole-archive order was broken",
            )

            bad_proc = subprocess.run(
                [str(cc_wrapper), "-o"],
                capture_output=True,
                text=True,
            )
            self.assertNotEqual(bad_proc.returncode, 0)
            self.assertIn("missing argument for -o", bad_proc.stderr)

            # Verify --version query, zero-input error, and -D flags ending in
            # source/library suffixes (.c, .so.0).
            ver_out = _run([str(cc_wrapper), "--version"])
            self.assertIn("clang", ver_out.lower())

            empty_proc = subprocess.run(
                [str(cc_wrapper)], capture_output=True, text=True
            )
            self.assertNotEqual(empty_proc.returncode, 0)
            self.assertIn("no input files", empty_proc.stderr)

            joined_obj = tmp_path / "joined_flag_check.o"
            _run(
                [
                    str(cc_wrapper),
                    "-std=c17",
                    "-DMK_TEST_SONAME=libc.so.0",
                    "-DMK_TEST_SRC=foo.c",
                    "-c",
                    f"-o{joined_obj}",
                    str(wa_c),
                ]
            )
            self.assertTrue(joined_obj.is_file())


def main() -> int:
    global _BUILD_DIR, _ARCH, _VERSION, _ELF_MACHINE, _READELF
    ap = argparse.ArgumentParser()
    ap.add_argument("--build-dir", required=True)
    ap.add_argument("--arch", required=True)
    ap.add_argument("--version", required=True)
    ap.add_argument("--elf-machine", required=True)
    ap.add_argument("--readelf", default="llvm-readelf")
    args, _ = ap.parse_known_args()
    _BUILD_DIR = Path(args.build_dir)
    _ARCH = args.arch
    _VERSION = args.version
    _ELF_MACHINE = args.elf_machine
    _READELF = args.readelf

    suite = unittest.defaultTestLoader.loadTestsFromTestCase(
        DebSdkPackagingTests
    )
    runner = unittest.TextTestRunner(verbosity=2)
    result = runner.run(suite)
    return 0 if result.wasSuccessful() else 1


if __name__ == "__main__":
    sys.exit(main())
