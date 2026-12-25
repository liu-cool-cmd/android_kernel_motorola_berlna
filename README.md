# Motorola Edge 2021 (`berlna` / SM7325) Kernel

**English** | [简体中文](README_zh.md)

Production-audited **Linux 5.4.254** QGKI kernel for Motorola Edge 2021 (`XT2141-2` / `berlna`, Snapdragon 778G / SM7325 / Lahaina) running stock Android 13, featuring **SukiSU Nova**, **SUSFS v2.4.0**, **zero-ABI-drift MGLRU + MMU Walk**, **ZRAM Recompression (`lz4 -> zstd`)**, **Re:Kernel v8.5**, **BTF 5.4**, **Samsung SSG**, **TCP BBR**, and **ARM64 NEON LZ4**.

> Companion userspace optimizer module: **[liu-cool-cmd/berlna-mem-opt](https://github.com/liu-cool-cmd/berlna-mem-opt)** (standalone Rust `berlna-mmd` daemon + G3 tuning + BBR/FQ & SSG activation, **0 SELinux rules**, **0 UFS writeback**).

---

## Feature Matrix

| Category | Component | Notes |
|---|---|---|
| **Stock Hardware** | `techpack/dataipa` + `techpack/video` | Full 5G NR_SA / IPA / GSI / Venus support; **67/67 active** & **107/107 top-level** stock vendor modules load with zero CRC mismatches |
| **Root & Hiding** | SukiSU Nova (`builtin-new`) + SUSFS v2.4.0 | Inline hooks, `KPM=n`, full kallsyms stealth for `susfs`/`kernelsu`/`sukisu` |
| **Memory (MGLRU)** | Multi-Gen LRU + MMU Walk | Default `0x0003` (runtime switchable via `/sys/kernel/mm/lru_gen/enabled`); zero DWARF layout drift across 16 core structs |
| **Memory (ZRAM)** | `CONFIG_ZRAM_MULTI_COMP` + `CONFIG_ZRAM_TRACK_ENTRY_ACTIME` | Backported Linux 6.2–6.19 `recomp_algorithm`, batched `recompress` (`max_pages=`, `priority=`, `threshold=`), incompressible writeback, packed `u32` second `ac_time` (16 B/slot, 0 extra vmalloc overhead), upstream stability/race fixes |
| **Compression** | ARM64 `lz4armv8.S` + `crypto/zstd` `compression_level` | Configurable `/sys/module/zstd/parameters/compression_level` (`1..22`, default `3`) with per-context snapshot safety |
| **I/O & Network** | Samsung SSG + TCP BBR + `fq` / `fq_codel` | Compiled in; kernel keeps stock `bfq` / `cubic` defaults until switched at runtime (enabled by default in `berlna-mem-opt v1.0.2`) |
| **Ecosystem** | `TMPFS_XATTR` / `TMPFS_POSIX_ACL` + Re:Kernel v8.5 + BTF 5.4 | Mountify tmpfs backend ready; Cirno Recycle+ Netlink backend (`/proc/rekernel/22`); 5.4-compatible `.BTF` (`pahole v1.25`, `max_kind=15`) |
| **Stability & Hardening** | Strict CFI + ThinLTO + MODVERSIONS + 23 upstream fixes | `CFI_PERMISSIVE=n`, `INIT_ON_ALLOC_DEFAULT_ON=y`, `INIT_STACK_ALL_ZERO=y`, `QCOM_RTIC=y`; high-overhead debug options disabled |

---

## Branches & Tags

| Branch / Tag | Description |
|---|---|
| `sukisu-nova-susfs-perf-mglru-zramcomp` *(default)* | Current stable release with ZRAM Recompression + configurable `zstd` level |
| `freeze-sukisu-nova-susfs-perf-mglru-zramcomp` *(tag)* | Release tag matching flashed `boot_a` image |
| `sukisu-nova-susfs-perf-mglru` / `freeze-sukisu-nova-susfs-perf-mglru` | Previous frozen release (MGLRU without ZRAM Recompression) |
| `baseline-5.4.254-techpacks` *(tag)* | Clean stock-equivalent baseline with full Techpacks |

---

## Verification & Offline Gates

Every release passes 6 strict offline gates before device testing:
1. **Kconfig audit**: enforces strict CFI, ThinLTO, MODVERSIONS, `KPM=n`, and all expected subsystems.
2. **DWARF `pahole` check**: 0 layout diff lines across 16 core kernel structs (`mm_struct`, `mem_cgroup`, `pglist_data`, `page`, `task_struct`, etc.).
3. **Zero ABI drift**: `Module.symvers` 0-line diff vs frozen baseline; `67/67` active (`5379/5379`) and `107/107` top-level stock modules (`0` CRC mismatches).
4. **BTF 5.4 compatibility**: `magic=0xeb9f`, `version=1`, `max_kind=15`, `kinds>15={}`.
5. **Kallsyms stealth**: no `susfs`/`kernelsu`/`sukisu` symbol leaks.
6. **Completeness & boot repack**: Kbuild linkage, initcall ordering, OF compat tables, and AOSP `mkbootimg` boot v3 roundtrip verification.

Live validation on `XT2141-2` (`boot_a`): SELinux `Enforcing`, 5G `NR_SA` voice/data + Wi-Fi + 67/67 modules OK, bit-exact SHA-256 `zram1` recompression check (`zstd` levels 3 & 1), 20-cycle concurrent `idle`/`recompress`/`compact` stress test with **0 `dmesg` errors**.

---

## Downloads & Companion Module

- Kernel images (`Image`, `boot-flashed-unsigned.img`, `SHA256SUMS.txt`): [Releases](https://github.com/liu-cool-cmd/android_kernel_motorola_berlna/releases)
- Userspace daemon & tuning module: [berlna-mem-opt Releases](https://github.com/liu-cool-cmd/berlna-mem-opt/releases)

> **Flashing note**: `boot-flashed-unsigned.img` is an unsigned boot v3 image for unlocked bootloaders. Verify your active slot (`fastboot getvar current-slot`) and flash only `boot_a` (or test temporarily with `fastboot boot`). Do not modify `vendor`.

## Build Notes

- Toolchain: Android Clang `r383902b1` (`LLVM=1 LLVM_IAS=0`), GCC 4.9 binutils (`aarch64-linux-android-4.9`, `arm-linux-androideabi-4.9`), `pahole v1.25` for BTF 5.4.
- Required external companion trees (not vendored in this repo):
  - `KernelSU/` (SukiSU Nova `builtin-new` @ `5a3ec414`) symlinked at `drivers/kernelsu -> ../KernelSU/kernel`
  - `techpack/dataipa` @ `949b28795`
  - `techpack/video` @ `264bc5f57`
- Stock Linux README is intentionally preserved unmodified as `README`.

## License

Linux kernel source is licensed under GPL-2.0 (`COPYING`).
