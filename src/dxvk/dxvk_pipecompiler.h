#pragma once

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <queue>
#include <vector>

#include "../util/thread.h"

#include "dxvk_include.h"
#include "dxvk_graphics_state.h"

namespace dxvk {

  class DxvkDevice;
  class DxvkGraphicsPipeline;
  class DxvkRenderPass;

  /**
   * \brief Asynchronous graphics pipeline compiler
   *
   * Compiles graphics pipelines on background worker threads
   * to prevent shader compilation stutters during gameplay.
   */
  class DxvkPipeCompiler : public RcObject {

  public:

    DxvkPipeCompiler(const DxvkDevice* device);
    ~DxvkPipeCompiler();

    /**
     * \brief Queues a graphics pipeline for asynchronous compilation
     *
     * \param [in] pipeline The graphics pipeline object
     * \param [in] state Pipeline state info
     * \param [in] renderPass Render pass instance
     */
    void queueCompilation(
            DxvkGraphicsPipeline*           pipeline,
      const DxvkGraphicsPipelineStateInfo&  state,
      const DxvkRenderPass*                 renderPass);

    /**
     * \brief Checks whether any async compilation is active or queued
     * \returns \c true if workers are busy
     */
    bool isCompiling() const {
      return m_active.load(std::memory_order_acquire) > 0;
    }

    /**
     * \brief Stops all background compiler worker threads
     */
    void stop();

  private:

    struct PipelineEntry {
      DxvkGraphicsPipeline*         pipeline;
      DxvkGraphicsPipelineStateInfo state;
      const DxvkRenderPass*         renderPass;
    };

    std::atomic<bool>         m_compilerStop = { false };
    std::atomic<uint32_t>     m_active       = { 0u };

    dxvk::mutex               m_compilerLock;
    dxvk::condition_variable  m_compilerCond;
    std::queue<PipelineEntry> m_compilerQueue;
    std::vector<dxvk::thread> m_compilerThreads;

    void runCompilerThread();

  };

}
