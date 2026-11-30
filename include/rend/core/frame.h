#ifndef REND_CORE_FRAME_H
#define REND_CORE_FRAME_H

#include "rend/rend_api.h"
#include "rend/api/vulkan/swapchain_acquire.h"

#include <stdint.h>
#include <string>
#include <vector>

namespace rend
{

class CommandBuffer;
class DescriptorSet;
class Semaphore;
class Fence;
class Framebuffer;
class GPUBuffer;
class GPUTexture;

struct REND_API FrameData
{
    uint32_t       frame{ 0 };
    GPUTexture*    backbuffer_texture{ nullptr };
    CommandBuffer* draw_cmd{ nullptr };
    CommandBuffer* load_cmd{ nullptr };
    Semaphore*     load_sem{ nullptr };
    Fence*         submit_fen{ nullptr };
    SwapchainAcquire acquire;

    std::vector<Framebuffer*> framebuffers;
    std::vector<GPUTexture*>  render_targets;
    std::vector<GPUBuffer*>   staging_buffers_used;
    DescriptorSet* current_view_set{ nullptr };
    DescriptorSet* current_material_set{ nullptr };

    [[nodiscard]] GPUTexture*  find_render_target(const std::string& name) const;
    //[[nodiscard]] Framebuffer* find_framebuffer(const std::string& name) const;
};

}

#endif
