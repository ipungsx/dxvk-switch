#include <algorithm>

#include "dxvk_device.h"
#include "dxvk_graphics.h"
#include "dxvk_pipecompiler.h"

namespace dxvk {

  DxvkPipeCompiler::DxvkPipeCompiler(const DxvkDevice* device) {
    uint32_t sysCpuCount = dxvk::thread::hardware_concurrency();
    uint32_t threadCount = (sysCpuCount * 1u) / 2u;

    if (device->config().numAsyncThreads > 0)
      threadCount = uint32_t(device->config().numAsyncThreads);

    if (threadCount < 1u)
      threadCount = 1u;

    if (env::is32BitHostPlatform())
      threadCount = std::min(threadCount, 4u);

    Logger::info(str::format("DXVK-Switch: Async pipeline compiler using ", threadCount, " thread(s)"));

    m_compilerThreads.resize(threadCount);

    for (uint32_t i = 0; i < threadCount; i++) {
      m_compilerThreads.at(i) = dxvk::thread(
        [this] { this->runCompilerThread(); });
    }
  }


  DxvkPipeCompiler::~DxvkPipeCompiler() {
    this->stop();
  }


  void DxvkPipeCompiler::queueCompilation(
          DxvkGraphicsPipeline*           pipeline,
    const DxvkGraphicsPipelineStateInfo&  state,
    const DxvkRenderPass*                 renderPass) {
    std::unique_lock<dxvk::mutex> lock(m_compilerLock);
    m_active.fetch_add(1u, std::memory_order_release);
    m_compilerQueue.push({ pipeline, state, renderPass });
    m_compilerCond.notify_one();
  }


  void DxvkPipeCompiler::stop() {
    if (m_compilerStop.exchange(true))
      return;

    { std::unique_lock<dxvk::mutex> lock(m_compilerLock);
      m_compilerCond.notify_all();
    }

    for (dxvk::thread& thread : m_compilerThreads) {
      if (thread.joinable())
        thread.join();
    }

    m_compilerThreads.clear();
  }


  void DxvkPipeCompiler::runCompilerThread() {
    env::setThreadName("dxvk-async");

    while (!m_compilerStop.load(std::memory_order_acquire)) {
      PipelineEntry entry;

      { std::unique_lock<dxvk::mutex> lock(m_compilerLock);

        m_compilerCond.wait(lock, [this] {
          return m_compilerStop.load(std::memory_order_acquire)
              || !m_compilerQueue.empty();
        });

        if (m_compilerStop.load(std::memory_order_acquire))
          break;

        entry = std::move(m_compilerQueue.front());
        m_compilerQueue.pop();
      }

      entry.pipeline->compilePipeline(entry.state, entry.renderPass);
      m_active.fetch_sub(1u, std::memory_order_release);
    }
  }

}
