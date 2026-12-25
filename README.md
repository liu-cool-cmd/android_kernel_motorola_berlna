**English** | [简体中文](README_zh.md)

# Motorola Edge 2021 (`berlna`) Kernel

A modernized **Linux 5.4.254** kernel for Motorola Edge 2021 (`XT2141-2`) on stock Android 13 — built for full stock hardware compatibility, better memory retention, and modern root support.

[![Latest Release](https://img.shields.io/github/v/release/liu-cool-cmd/android_kernel_motorola_berlna?label=Release&logo=github)](https://github.com/liu-cool-cmd/android_kernel_motorola_berlna/releases/latest)
[![Platform](https://img.shields.io/badge/Platform-SM7325%20%2F%20Android%2013-blue)](#compatibility)
[![License: GPL v2](https://img.shields.io/badge/License-GPL%20v2-orange)](COPYING)

## Highlights

- **100% Stock Hardware**: Includes full Qualcomm Techpacks (`dataipa` + `video`) with zero module ABI drift — 5G, Wi-Fi, camera, audio, and all stock vendor modules work out of the box.
- **Modern Memory Management**: Backports **MGLRU** and **ZRAM Recompression** (`lz4` fast path + `zstd` background recompression) to keep more apps alive without slowing down foreground use.
- **Root & Ecosystem Ready**: Built-in **SukiSU Nova** + **SUSFS v2.4.0**, **Re:Kernel v8.5**, **TMPFS XATTR** (Mountify), and **BTF 5.4**.
- **Security Preserved**: Keeps strict Clang CFI, ThinLTO, MODVERSIONS, and SELinux Enforcing untouched (`KPM` disabled).

## Companion Module

For automatic ZRAM Recompression, memory tuning, TCP BBR, and Samsung SSG activation, pair this kernel with:

👉 **[liu-cool-cmd/berlna-mem-opt](https://github.com/liu-cool-cmd/berlna-mem-opt)**

## Compatibility

- **Device**: Motorola Edge 2021 (`berlna` / `XT2141-2`, Snapdragon 778G / SM7325)
- **ROM**: Stock Motorola Android 13 (`RETCA` / `RETUS`, `5.4.254` QGKI)
- **Bootloader**: Unlocked (unsigned `boot` v3 images)

## Installation

1. Download `boot-flashed-unsigned.img` from [Releases](https://github.com/liu-cool-cmd/android_kernel_motorola_berlna/releases).
2. Test temporarily first before flashing:
   ```bash
   fastboot boot boot-flashed-unsigned.img
   ```
3. Once verified, check your active slot and flash `boot`:
   ```bash
   fastboot getvar current-slot
   fastboot flash boot_a boot-flashed-unsigned.img
   fastboot reboot
   ```

> [!NOTE]
> Only flash `boot` (do not modify `vendor`). Kernel defaults stay close to stock (`cubic`, `bfq`); runtime optimizations are toggled by [berlna-mem-opt](https://github.com/liu-cool-cmd/berlna-mem-opt).

## Branches & Tags

| Ref | Purpose |
|---|---|
| `sukisu-nova-susfs-perf-mglru-zramcomp` *(default)* | Latest stable with ZRAM Recompression |
| `sukisu-nova-susfs-perf-mglru` | Frozen MGLRU release (without ZRAM Recompression) |
| `baseline-5.4.254-techpacks` *(tag)* | Clean stock-equivalent baseline with full Techpacks |

<details>
<summary><strong>Technical Details & Verification Gates</strong></summary>

### Integrated Subsystems
- **Memory**: Zero-ABI-drift MGLRU + MMU Walk (default `0x0003`); Linux 6.2–6.19 `CONFIG_ZRAM_MULTI_COMP` (`recomp_algorithm`, `max_pages=`, `priority=`, `threshold=`, incompressible writeback) + packed 16-byte `CONFIG_ZRAM_TRACK_ENTRY_ACTIME`; configurable `/sys/module/zstd/parameters/compression_level` (`1..22`, default `3`).
- **Performance & I/O**: ARM64 NEON `lz4armv8.S`, Samsung `ssg` I/O scheduler, TCP `bbr` + `fq` / `fq_codel`, 23 upstream Linux `5.4.254..5.4.302` fixes, high-overhead vendor debug options disabled.
- **Root & Hooks**: SukiSU Nova (`builtin-new`) + SUSFS v2.4.0 (inline hooks, kallsyms stealth), Re:Kernel v8.5 static Netlink (`/proc/rekernel`), `TMPFS_XATTR` / `TMPFS_POSIX_ACL`, `.BTF` via `pahole v1.25` (`max_kind=15`).

### Offline Regression Gates
- `Module.symvers`: **0-line diff** vs frozen baseline (`67/67` active & `107/107` top-level stock modules, `0` CRC mismatches).
- DWARF `pahole`: **0 layout diffs** across 16 core kernel structs; `zram_table_entry` remains `16` bytes.
- Live tests: 5G NR_SA voice/data, bit-exact SHA-256 `zram1` recompression (`zstd` L3 & L1), and 20-cycle concurrent stress test with `0` `dmesg` errors.

</details>

<details>
<summary><strong>Building from Source</strong></summary>

- **Toolchain**: Android Clang `r383902b1` (`LLVM=1 LLVM_IAS=0`), GCC 4.9 binutils (`aarch64-linux-android-4.9`, `arm-linux-androideabi-4.9`), `pahole v1.25`.
- **External companion trees** (not vendored here):
  - `KernelSU/` (SukiSU Nova `builtin-new` @ `5a3ec414`), symlinked at `drivers/kernelsu -> ../KernelSU/kernel`
  - `techpack/dataipa` @ `949b28795`
  - `techpack/video` @ `264bc5f57`
- The upstream Linux `README` is intentionally preserved unmodified.

</details>

## License

Licensed under **GPL-2.0**. See [COPYING](COPYING).
