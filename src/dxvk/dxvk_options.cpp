#include <algorithm>

#include "dxvk_options.h"

namespace dxvk {

  DxvkOptions::DxvkOptions(const Config& config) {
    enableDebugUtils      = config.getOption<bool>    ("dxvk.enableDebugUtils",       false);
    enableStateCache      = config.getOption<bool>    ("dxvk.enableStateCache",       true);
    numCompilerThreads    = config.getOption<int32_t> ("dxvk.numCompilerThreads",     2);
    useRawSsbo            = config.getOption<Tristate>("dxvk.useRawSsbo",             Tristate::Auto);
    shrinkNvidiaHvvHeap   = config.getOption<Tristate>("dxvk.shrinkNvidiaHvvHeap",    Tristate::Auto);
    enableAsync           = config.getOption<bool>    ("dxvk.enableAsync",            true);
    numAsyncThreads       = config.getOption<int32_t> ("dxvk.numAsyncThreads",        2);
    preferCachedMemory    = config.getOption<Tristate>("dxvk.tilerMode",              Tristate::True);
    auto budget           = config.getOption<int32_t> ("dxvk.maxMemoryBudget",        1536);
    maxMemoryBudget       = VkDeviceSize(std::max(budget, 0)) << 20u;
    hud                   = config.getOption<std::string>("dxvk.hud", "");
  }

}
