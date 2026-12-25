[English](README.md) | **简体中文**

# Motorola Edge 2021 (`berlna`) 内核

面向 Motorola Edge 2021（`XT2141-2`）原厂 Android 13 的现代化 **Linux 5.4.254** 内核 —— 完整保留原厂硬件与模块兼容性，重点优化内存保活并集成主流 Root 生态。

[![Latest Release](https://img.shields.io/github/v/release/liu-cool-cmd/android_kernel_motorola_berlna?label=Release&logo=github)](https://github.com/liu-cool-cmd/android_kernel_motorola_berlna/releases/latest)
[![Platform](https://img.shields.io/badge/Platform-SM7325%20%2F%20Android%2013-blue)](#适用范围)
[![License: GPL v2](https://img.shields.io/badge/License-GPL%20v2-orange)](COPYING)

## 核心亮点

- **原厂硬件零缺失**：完整纳入高通 `dataipa` 与 `video` 独立源码树，5G、Wi-Fi、相机、音频及全部原厂内核模块零 ABI 漂移、开箱即用。
- **现代内存管理**：回移植 **MGLRU** 与 **ZRAM Recompression**（前台 `lz4` 高速路径 + 后台 `zstd` 二次压缩），显著提升后台保活且不拖慢前台流畅度。
- **Root 与生态完备**：内置 **SukiSU Nova** + **SUSFS v2.4.0**、**Re:Kernel v8.5**、**TMPFS XATTR**（Mountify）与 **BTF 5.4**。
- **安全机制不妥协**：保留严格 Clang CFI、ThinLTO、MODVERSIONS 与 SELinux Enforcing（不启用 `KPM`）。

## 配套模块

如需自动启用 ZRAM 二次压缩、G3 内存调优、TCP BBR 与三星 SSG 调度器，推荐搭配：

👉 **[liu-cool-cmd/berlna-mem-opt](https://github.com/liu-cool-cmd/berlna-mem-opt/blob/main/README_zh.md)**

## 适用范围

- **机型**：Motorola Edge 2021（`berlna` / `XT2141-2`，骁龙 778G / SM7325）
- **系统**：摩托罗拉原厂 Android 13（`RETCA` / `RETUS`，`5.4.254` QGKI）
- **前提**：已解锁 Bootloader（发布镜像为未签名 `boot` v3 格式）

## 刷入方式

1. 前往 [Releases](https://github.com/liu-cool-cmd/android_kernel_motorola_berlna/releases) 下载 `boot-flashed-unsigned.img`。
2. 建议先临时启动验证，不直接写入分区：
   ```bash
   fastboot boot boot-flashed-unsigned.img
   ```
3. 确认正常后，核对当前槽位并刷入 `boot` 分区：
   ```bash
   fastboot getvar current-slot
   fastboot flash boot_a boot-flashed-unsigned.img
   fastboot reboot
   ```

> [!NOTE]
> 仅需刷入 `boot` 分区，切勿修改 `vendor`。内核自身保持贴近原厂的默认策略（`cubic`、`bfq`），运行时优化由 [berlna-mem-opt](https://github.com/liu-cool-cmd/berlna-mem-opt/blob/main/README_zh.md) 统一管理。

## 分支与标签

| 分支 / 标签 | 说明 |
|---|---|
| `sukisu-nova-susfs-perf-mglru-zramcomp` *（默认）* | 当前稳定版，含 ZRAM Recompression |
| `sukisu-nova-susfs-perf-mglru` | 上一冻结版（含 MGLRU，不含 ZRAM Recompression） |
| `baseline-5.4.254-techpacks` *（tag）* | 含完整独立 Techpack 的原厂等价基线 |

<details>
<summary><strong>技术细节与验证门禁</strong></summary>

### 集成特性明细
- **内存子系统**：零 ABI 漂移 MGLRU + MMU Walk（默认 `0x0003`）；回移植 Linux 6.2–6.19 `CONFIG_ZRAM_MULTI_COMP`（`recomp_algorithm`、`max_pages=`、`priority=`、`threshold=`、不可压缩页回写）与紧凑 16 字节 `CONFIG_ZRAM_TRACK_ENTRY_ACTIME`；新增可调 `/sys/module/zstd/parameters/compression_level`（`1..22`，默认 `3`）。
- **性能与 I/O**：ARM64 NEON 汇编 `lz4armv8.S`、三星 `ssg` I/O 调度器、TCP `bbr` + `fq` / `fq_codel`、23 项 Linux `5.4.254..5.4.302` 上游稳定性与安全修复，关闭高开销原厂调试项。
- **Root 与扩展**：SukiSU Nova（`builtin-new`）+ SUSFS v2.4.0（Inline Hook + kallsyms 隐身）、Re:Kernel v8.5 静态 Netlink（`/proc/rekernel`）、`TMPFS_XATTR` / `TMPFS_POSIX_ACL`、5.4 兼容 `.BTF`（`pahole v1.25`，`max_kind=15`）。

### 离线与实机验证
- `Module.symvers` 与冻结基线 **0 行差异**（67/67 活跃模块、107/107 顶层原厂模块 **0 CRC 不匹配**）。
- `pahole` 检查 16 个核心内核结构体 **0 布局漂移**；`zram_table_entry` 仍为 `16` 字节。
- 实机已验证 5G NR_SA 语音/数据、`zram1` 逐位 SHA-256 完整性（`zstd` Level 3 & 1）及 20 轮并发压力测试（`0` `dmesg` 错误）。

</details>

<details>
<summary><strong>从源码编译</strong></summary>

- **工具链**：Android Clang `r383902b1`（`LLVM=1 LLVM_IAS=0`）、GCC 4.9 binutils、`pahole v1.25`。
- **外部源码依赖**（未直接打包于本仓库）：
  - `KernelSU/`（SukiSU Nova `builtin-new` @ `5a3ec414`），软链至 `drivers/kernelsu -> ../KernelSU/kernel`
  - `techpack/dataipa` @ `949b28795`
  - `techpack/video` @ `264bc5f57`
- 上游 Linux 原生无后缀 `README` 保持原样未修改。

</details>

## 许可证

基于 **GPL-2.0** 协议开源，详见 [COPYING](COPYING)。
