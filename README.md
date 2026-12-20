# DXVK-Switch

**Official DXVK `v1.10.3` + Async Shader Compilation, tuned specifically for Nintendo Switch hardware (NVIDIA Tegra X1 / Maxwell GM20B, Mesa NVK, 3-core Cortex-A57, and 4 GB unified LPDDR4 RAM).**

DXVK-Switch is based directly on official upstream [DXVK `v1.10.3`](https://github.com/doitsujin/dxvk/releases/tag/v1.10.3) (the lean Vulkan 1.1/1.2 branch supporting Direct3D 9, 10, 11, and DXGI), extended with asynchronous graphics pipeline compilation and Nintendo Switch-specific CPU/GPU/memory optimizations.

---

## Key Optimizations vs. Official DXVK `v1.10.3`

All defaults below can still be overridden per game via `dxvk.conf` or environment variables.

| Category | Setting / Component | Official DXVK 1.10.3 | DXVK-Switch 2.0.0 | Rationale for Nintendo Switch |
| :--- | :--- | :--- | :--- | :--- |
| **Async Shaders** | `dxvk.enableAsync`, `dxvk.numAsyncThreads` (`DXVK_ASYNC`) | Not included | `True`, `2` threads | Compiles graphics pipelines asynchronously on background workers to eliminate shader stutter during gameplay. |
| **State Cache** | `dxvk.numCompilerThreads` | `0` (auto) | `2` | Fast state-cache warmup without saturating all 3 application CPU cores. |
| **CPU/GPU Pipelining** | `d3d9.maxFrameLatency`, `dxgi.maxFrameLatency`, WSI swapchain images, `FlushImplicit` | `0`, 2+ images, `Inc=250us` | `maxFrameLatency=0` (up to 3), `>=3` swapchain images, `Inc=1000us`, `MaxPending=8`, `interval=0`, `tearFree=False` | Keeps CPU and GPU overlapped without acquire stalls and reduces `vkQueueSubmit` ioctl overhead. |
| **Unified Memory** | `dxvk.tilerMode` (`preferCachedMemory`), `d3d11.cachedDynamicResources` | Off / `""` | `True` / `"a"` | Maps host-visible buffers to `HOST_CACHED` LPDDR4 memory to avoid slow uncached ARM64 CPU writes (with automatic fallback). |
| **Memory Budget & Chunks** | `dxvk.maxMemoryBudget`, `d3d9.maxAvailableMemory`, `DxvkMemoryAllocator::pickChunkSize` | Unlimited / `4096` MiB / 128 MiB | `1536` MiB / `1024` MiB / `32 MiB` device & `8 MiB` (32-bit) or `16 MiB` (64-bit) host | Prevents OOM and 32-bit virtual address space fragmentation on 4 GB unified RAM. |
| **D3D9 GPU Tuning** | `d3d9.strictPow`, `d3d9.lenientClear`, `d3d9.invariantPosition`, `d3d9.deferSurfaceCreation`, `d3d9.samplerAnisotropy` | Strict / `False` / `-1` | `strictPow=False`, `lenientClear=True`, `invariantPosition=False`, `deferSurfaceCreation=True`, `samplerAnisotropy=2` | Reduces redundant GPU work and caps AF bandwidth on Maxwell GM20B. |
| **D3D11 GPU Tuning** | `d3d11.relaxedBarriers`, `d3d11.maxTessFactor`, `d3d11.invariantPosition`, `dxgi.deferSurfaceCreation`, `d3d11.samplerAnisotropy` | `False` / `0` / `True` / `-1` | `relaxedBarriers=True`, `maxTessFactor=8`, `invariantPosition=False`, `deferSurfaceCreation=True`, `samplerAnisotropy=2` | Caps expensive tessellation and pipeline stalls on 25.6 GB/s unified memory. |
| **UE3 / R6 Vegas Profile** | `d3d9.asyncEventQueries`, `d3d9.impreciseOcclusionQueries` (`R6Vegas2_Game.exe`) | Not included | Enabled for `R6Vegas_Game.exe` & `R6Vegas2_Game.exe` | Removes UE3 per-frame `D3DQUERYTYPE_EVENT` CPU-GPU stalls and uses fast boolean occlusion queries. |

---

## Installation

Download `dxvk-switch-<version>.tar.gz` or `dxvk-switch-<version>.zip` from [Releases](https://github.com/ipungsx/dxvk-switch/releases) and copy the DLLs from `build/x32/` (32-bit games) or `build/x64/` (64-bit games) into your Wine prefix or game directory.

---

## Building from Source

```bash
sudo apt-get update
sudo apt-get install -y mingw-w64 meson ninja-build glslang-tools make zip

sed 's/-gcc/-gcc-posix/g; s/-g++/-g++-posix/g' build-win32.txt > build-win32-posix.txt
sed 's/-gcc/-gcc-posix/g; s/-g++/-g++-posix/g' build-win64.txt > build-win64-posix.txt

make release CROSSFILE_32=build-win32-posix.txt CROSSFILE_64=build-win64-posix.txt
```

Output archives are written to `releases/dxvk-switch-<version>.tar.gz` and `releases/dxvk-switch-<version>.zip` containing stripped `x32` and `x64` DLLs (`d3d9.dll`, `d3d10core.dll`, `d3d11.dll`, `dxgi.dll`).

---

## License & Credits

- Based on [DXVK](https://github.com/doitsujin/dxvk) `v1.10.3` by Philip Rebohle (`doitsujin`), Joshua Ashton, and contributors, licensed under the **zlib/libpng license** (see [LICENSE](LICENSE)).
- The previous DXVK-Sarek-based branch is preserved on the `sarek-legacy` branch.
