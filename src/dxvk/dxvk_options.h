#pragma once

#include "../util/config/config.h"
#include "dxvk_include.h"

namespace dxvk {

  struct DxvkOptions {
    DxvkOptions() { }
    DxvkOptions(const Config& config);

    /// Enable debug utils (alternative to DXVK_PERF_EVENTS=1)
    bool enableDebugUtils;

    /// Enable state cache
    bool enableStateCache;

    /// Number of compiler threads
    /// when using the state cache
    int32_t numCompilerThreads;

    /// Shader-related options
    Tristate useRawSsbo;

    /// Workaround for NVIDIA driver bug 3114283
    Tristate shrinkNvidiaHvvHeap;

    /// Enable async graphics pipeline compilation
    bool enableAsync;

    /// Number of async pipeline compiler threads
    int32_t numAsyncThreads;

    /// Prefer HOST_CACHED memory for host-visible allocations (Switch unified RAM)
    Tristate preferCachedMemory;

    /// Override tracked Vulkan memory budget in bytes (0 = driver default)
    VkDeviceSize maxMemoryBudget;

    /// HUD elements
    std::string hud;
  };

}
