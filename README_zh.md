# Motorola Edge 2021 (`berlna` / SM7325) 内核

[English](README.md) | **简体中文**

面向 Motorola Edge 2021（`XT2141-2` / `berlna`，骁龙 778G / SM7325 / Lahaina）原厂 Android 13 的 **Linux 5.4.254** QGKI 内核，集成 **SukiSU Nova**、**SUSFS v2.4.0**、**零 ABI 漂移 MGLRU + MMU Walk**、**ZRAM Recompression（`lz4 → zstd`）**、**Re:Kernel v8.5**、**BTF 5.4**、**Samsung SSG**、**TCP BBR** 与 **ARM64 NEON LZ4**。

> 配套用户态优化模块：**[liu-cool-cmd/berlna-mem-opt](https://github.com/liu-cool-cmd/berlna-mem-opt)**（独立 Rust 守护进程 `berlna-mmd` + G3 调优 + 默认开启 BBR/FQ 与 SSG，**0 条 SELinux 规则**，**0 UFS 回写**）。

---

## 核心特性矩阵

| 类别 | 组件 | 说明 |
|---|---|---|
| **原厂硬件完整性** | `techpack/dataipa` + `techpack/video` | 完整支持 5G NR_SA / IPA / GSI / Venus；**67/67 活跃模块**与 **107/107 顶层原厂模块**全部零 CRC 不匹配 |
| **Root 与隐藏** | SukiSU Nova（`builtin-new`）+ SUSFS v2.4.0 | Inline Hook，`KPM=n`，`susfs`/`kernelsu`/`sukisu` 符号隐身 |
| **内存（MGLRU）** | Multi-Gen LRU + MMU Walk | 默认开启 `0x0003`（支持通过 `/sys/kernel/mm/lru_gen/enabled` 运行时切换）；16 个核心结构体 DWARF 零布局漂移 |
| **内存（ZRAM）** | `CONFIG_ZRAM_MULTI_COMP` + `CONFIG_ZRAM_TRACK_ENTRY_ACTIME` | 回移植 Linux 6.2–6.19 的 `recomp_algorithm`、分批 `recompress`（`max_pages=` / `priority=` / `threshold=`）、不可压缩页回写接口、紧凑 `u32` 秒级 `ac_time`（保持每槽 16 B，零额外 vmalloc 开销）及上游竞态/稳定性修复 |
| **压缩后端** | ARM64 `lz4armv8.S` + `crypto/zstd` `compression_level` | 新增 `/sys/module/zstd/parameters/compression_level`（`1..22`，默认 `3`），按上下文快照参数避免动态修改尺寸错配 |
| **I/O 与网络** | Samsung SSG + TCP BBR + `fq` / `fq_codel` | 已编入内核；内核保留原厂 `bfq` / `cubic` 默认值，运行时可切换（`berlna-mem-opt v1.0.2` 默认开启） |
| **生态扩展** | `TMPFS_XATTR` / `TMPFS_POSIX_ACL` + Re:Kernel v8.5 + BTF 5.4 | 支持 Mountify TMPFS 后端、Cirno Recycle+ Netlink 后端（`/proc/rekernel/22`）以及 5.4 兼容 `.BTF`（`pahole v1.25`，`max_kind=15`） |
| **安全与稳定性** | 严格 CFI + ThinLTO + MODVERSIONS + 23 项上游修复 | `CFI_PERMISSIVE=n`、`INIT_ON_ALLOC_DEFAULT_ON=y`、`INIT_STACK_ALL_ZERO=y`、`QCOM_RTIC=y`；关闭高开销调试选项 |

---

## 分支与标签

| 分支 / 标签 | 说明 |
|---|---|
| `sukisu-nova-susfs-perf-mglru-zramcomp` *（默认）* | 当前稳定版本，含 ZRAM Recompression 与可调 `zstd` 等级 |
| `freeze-sukisu-nova-susfs-perf-mglru-zramcomp` *（tag）* | 与实机刷入 `boot_a` 一致的冻结发布标签 |
| `sukisu-nova-susfs-perf-mglru` / `freeze-sukisu-nova-susfs-perf-mglru` | 上一冻结版本（MGLRU，不含 ZRAM Recompression） |
| `baseline-5.4.254-techpacks` *（tag）* | 含完整独立 Techpack 的原厂等价基线 |

---

## 离线门禁与实机验证

每次发布前均通过 6 项严格离线门禁：
1. **Kconfig 校验**：严格 CFI、ThinLTO、MODVERSIONS、`KPM=n` 及关键特性断言。
2. **DWARF `pahole` 布局检查**：16 个核心内核结构体零差异。
3. **零 ABI 漂移**：`Module.symvers` 与冻结基线 **0 行差异**；67/67 活跃模块（`5379/5379`）与 107/107 顶层原厂模块零 CRC 不一致。
4. **BTF 5.4 兼容性**：`magic=0xeb9f`、`version=1`、`max_kind=15`、`kinds>15={}`。
5. **Kallsyms 隐身**：`susfs`/`kernelsu`/`sukisu` 零泄露。
6. **完整性审计与启动镜像回环校验**：Kbuild 链接、initcall 顺序、OF 匹配表与 AOSP `mkbootimg` v3 校验。

`XT2141-2` 实机冷启动验证：SELinux `Enforcing`、5G `NR_SA` 语音/数据与 Wi-Fi 正常、67/67 原厂模块正常、`zram1` 逐位 SHA-256 校验通过（`zstd` Level 3 & 1）、20 轮并发 `idle`/`recompress`/`compact` 压测 **0 `dmesg` 错误**。

---

## 下载与刷入说明

- 内核镜像（`Image`、`boot-flashed-unsigned.img`、`SHA256SUMS.txt`）：[Releases](https://github.com/liu-cool-cmd/android_kernel_motorola_berlna/releases)
- 配套用户态守护与调优模块：[berlna-mem-opt Releases](https://github.com/liu-cool-cmd/berlna-mem-opt/releases)

> **注意**：`boot-flashed-unsigned.img` 为未签名 boot v3 镜像，仅适用于已解锁 Bootloader 设备。刷入前请先确认当前槽位（`fastboot getvar current-slot`），建议先用 `fastboot boot` 临时启动测试，确认无误后再刷入 `boot_a`，切勿修改 `vendor` 分区。

## 编译说明

- 工具链：Android Clang `r383902b1`（`LLVM=1 LLVM_IAS=0`）、GCC 4.9 binutils、`pahole v1.25`。
- 外部依赖源码树（未直接内置于本仓库）：
  - `KernelSU/`（SukiSU Nova `builtin-new` @ `5a3ec414`），软链至 `drivers/kernelsu -> ../KernelSU/kernel`
  - `techpack/dataipa` @ `949b28795`
  - `techpack/video` @ `264bc5f57`
- 上游 Linux 原有 `README` 保持原样未修改。

## 许可证

Linux 内核源码采用 GPL-2.0 许可证（详见 `COPYING`）。
