# DXVK-Switch

**Vulkan 1.1/1.2 implementation of Direct3D 3, 5, 6, 7, 8, 9, 10, and 11 tuned specifically for Nintendo Switch hardware (NVIDIA Tegra X1 / Maxwell GM20B, Mesa NVK, 3-core Cortex-A57, and 4 GB unified RAM).**

DXVK-Switch is a standalone fork of [DXVK-Sarek](https://github.com/pythonlover02/DXVK-Sarek) `v1.15.0` (itself based on the DXVK `1.10.x` branch), built and maintained for Windows compatibility layers on Nintendo Switch such as **Autorun / Wine-NX**.

---

## Development & Design Rationale

### Why DXVK-Sarek (1.10.x) Instead of Upstream DXVK 2.x/3.x?

- **Maxwell GM20B / NVK architecture:** Upstream DXVK 2.x and 3.x require modern Vulkan 1.3 extensions (full Graphics Pipeline Library, descriptor buffers/heaps, extended dynamic state 3) designed for desktop Turing/RDNA2+ GPUs. On Tegra X1 (Maxwell), those paths add overhead or fail to initialize.
- **Lightweight Vulkan 1.1/1.2 pipeline:** DXVK-Sarek keeps the leaner 1.10.x architecture with optional extension fallbacks, persistent pipeline state cache, `dyasync` deferred shader compilation, and full legacy DirectDraw/D3D8/D3D9/D3D10/D3D11 support.
- **Tuned out of the box:** Rather than requiring every user to maintain custom `dxvk.conf` files for every game, DXVK-Switch bakes Nintendo Switch-appropriate defaults directly into the binaries and memory allocator while still respecting per-game `dxvk.conf` overrides.

### Planned Development Areas

- Further NVK / Maxwell GM20B shader and descriptor overhead reductions.
- Per-game profiles for popular D3D8/D3D9/D3D11 titles running on Switch.
- Tracking relevant bugfixes and backports from upstream DXVK and DXVK-Sarek.

---

## Differences vs. Upstream DXVK & DXVK-Sarek

All defaults below can still be overridden per game via `dxvk.conf` or the Autorun launcher's **DXVK options** menu.

| Category | Setting / Component | Upstream Sarek Default | DXVK-Switch Default | Rationale for Nintendo Switch |
| :--- | :--- | :--- | :--- | :--- |
| **CPU Scheduling** | `dxvk.numCompilerThreads` | `0` (auto / multi-core) | `2` | Uses 2 compiler workers for fast state-cache warmup while leaving CPU headroom for the game and x86 translator. |
| **Shader Compilation** | `dxvk.numShaderCompilerThreads` | `0` (auto) | `2` | Doubles background `dyasync` pipeline compilation throughput without saturating all 3 cores. |
| **Async Shaders** | `dxvk.shaderCompilationMethod` | `"dyasync"` | `"dyasync"` | Eliminates major shader compilation freezes during gameplay. |
| **Memory Budget** | `dxvk.maxMemoryBudget` | `0` (driver default) | `1536` MiB | Protects against OOM crashes on 4 GB unified RAM shared with Horizon OS, Wine, and translator. |
| **D3D9 VRAM Cap** | `d3d9.maxAvailableMemory` | `4096` MiB | `1024` MiB | Prevents 32-bit D3D9 titles from exhausting virtual address space or unified memory. |
| **Allocator Chunks** | `DxvkMemoryAllocator::determineMaxChunkSize` | Up to 128–256 MiB | `32 MiB` device / `8 MiB` (32-bit) or `16 MiB` (64-bit) mappable | Reduces address-space fragmentation in 32-bit processes and keeps memory growth granular. |
| **Unified Memory** | `dxvk.tilerMode` (`preferCachedMemory`) | `Auto` (off on NVK) | `True` | Maps host-visible buffers to `HOST_CACHED` LPDDR4 memory to avoid slow uncached ARM64 CPU writes. |
| **Maxwell Shader Math** | `dxvk.lowerSinCos` | `Auto` | `False` | Uses native Maxwell GM20B hardware SFU `sin`/`cos` instructions instead of software Taylor emulation. |
| **D3D9 GPU Tuning** | `d3d9.strictPow`, `d3d9.lenientClear`, `d3d9.invariantPosition`, `d3d9.deferSurfaceCreation`, `d3d9.cachedDynamicBuffers` | Strict / `False` | `strictPow=False`, `lenientClear=True`, `invariantPosition=False`, `deferSurfaceCreation=True`, `cachedDynamicBuffers=True` | Cuts redundant GPU work and improves dynamic vertex/index buffer updates on unified memory. |
| **D3D11 GPU Tuning** | `d3d11.relaxedBarriers`, `d3d11.maxTessFactor`, `d3d11.invariantPosition`, `d3d11.deferSurfaceCreation` | `False` / `0` / `True` | `relaxedBarriers=True`, `maxTessFactor=8`, `invariantPosition=False`, `deferSurfaceCreation=True` | Caps expensive tessellation and reduces pipeline stall barriers on low-bandwidth (25.6 GB/s) memory. |
| **Texture Filtering** | `d3d9.samplerAnisotropy`, `d3d11.samplerAnisotropy` | `-1` (game) | `2` | Caps anisotropic filtering overhead on GM20B while retaining crisp ground textures. |
| **CPU/GPU Pipelining** | `d3d9.maxFrameLatency`, `dxgi.maxFrameLatency`, WSI swapchain images, `FlushImplicit` | `0`, 2+ images, `Inc=250us` | `maxFrameLatency=0` (up to 3), `>=3` swapchain images, `Inc=1000us`, `MaxPending=8`, `interval=0`, `tearFree=False` | Eliminates CPU-GPU lockstep bubbles and reduces `vkQueueSubmit` ioctl overhead so CPU and GPU stay saturated in parallel. |
| **Identification** | Log & HUD banner | `DXVK-Sarek` | `DXVK-Switch` | Clearly identifies active build in logs and `DXVK_HUD=version`. |
| **Build Fix** | `src/ddraw/d3d_process_vertices.h` | `std::sqrtf` | `sqrtf` | Fixes 32-bit MinGW-w64 POSIX cross-compilation. |

---

## Usage

### With Autorun (Recommended)

In **Autorun** (`ipungsx/autorunFORK` `v2640-perf-3` or newer):
1. Open the game's settings menu.
2. Select **DXVK version** -> **DXVK Switch** -> choose the latest release (e.g. `1.0.0`).
3. Autorun automatically downloads, verifies, and installs both `x32` and `x64` DLLs.

### Manual Installation

Download `dxvk-switch-<version>.tar.gz` or `dxvk-switch-<version>.zip` from [Releases](https://github.com/ipungsx/dxvk-switch/releases) and extract the DLLs from `build/x32/` (for 32-bit games) or `build/x64/` (for 64-bit games) into the target Wine prefix or next to the game executable.

---

## Build Instructions

### Requirements (Ubuntu / Debian)

```bash
sudo apt-get update
sudo apt-get install -y mingw-w64 meson ninja-build glslang-tools make zip
```

### Clone & Build

```bash
git clone --recurse-submodules https://github.com/ipungsx/dxvk-switch.git
cd dxvk-switch

sed 's/-gcc/-gcc-posix/g; s/-g++/-g++-posix/g' build-win32.txt > build-win32-posix.txt
sed 's/-gcc/-gcc-posix/g; s/-g++/-g++-posix/g' build-win64.txt > build-win64-posix.txt

make release CROSSFILE_32=build-win32-posix.txt CROSSFILE_64=build-win64-posix.txt
```

The resulting archives are written to `releases/dxvk-switch-<version>.tar.gz` and `releases/dxvk-switch-<version>.zip` containing stripped `x32` and `x64` DLLs (`ddraw.dll`, `d3d8.dll`, `d3d9.dll`, `d3d10core.dll`, `d3d11.dll`, `dxgi.dll`).

---

## Credits & Acknowledgments

DXVK-Switch stands on the shoulders of the open-source Vulkan and Wine ecosystem:

- **[DXVK](https://github.com/doitsujin/dxvk):** Philip Rebohle (`doitsujin`), Joshua Ashton, and all upstream DXVK contributors for creating and maintaining DXVK.
- **[DXVK-Sarek](https://github.com/pythonlover02/DXVK-Sarek):** `pythonlover02` and contributors (`Blisto91`, `AmerXz`, `Gcenx`, `WinterSnowfall`, `zeyadadev`) for keeping Vulkan 1.1/1.2 support, `dyasync`, and legacy GPU compatibility alive.
- **Nintendo Switch Linux / Homebrew & Translation Communities:** Maintainers of Autorun / Wine-NX, Mesa NVK, Box64, and FEX-Emu.

---

## Legal & License

### License

DXVK-Switch is distributed under the **zlib/libpng license** — see the [LICENSE](LICENSE) file for the full text.

In accordance with the zlib/libpng license:
- Original copyright notices (`Copyright (c) 2017-2021 Philip Rebohle`, `Copyright (c) 2019-2021 Joshua Ashton`) are preserved unaltered in `LICENSE` and source files.
- This repository is plainly marked as an altered, independent derivative of DXVK and DXVK-Sarek, and is not represented as the original upstream software.

### Trademark & Independence Disclaimer

- **DXVK-Switch is an independent, community-maintained open-source project.** It is not affiliated with, authorized, endorsed, or sponsored by **Nintendo Co., Ltd.**, **NVIDIA Corporation**, or **Microsoft Corporation**.
- This repository contains **no proprietary Nintendo SDK code, firmware, cryptographic keys, or copyrighted game assets**.
- "Nintendo Switch", "Tegra", "Maxwell", "Direct3D", "DirectX", and "Vulkan" are trademarks or registered trademarks of their respective owners and are used solely for technical hardware and API compatibility identification.
- This software is provided **"as-is"**, without warranty of any kind.
