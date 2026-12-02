#ifndef REND_CORE_PIPELINE_H
#define REND_CORE_PIPELINE_H

#include "rend/rend_api.h"
#include "rend/core/gpu_resource.h"
#include "rend/core/rend_constants.h"
#include "rend/core/rend_defs.h"
#include "rend/core/rend_object.h"

#include <array>
#include <cstdint>
#include <string>

namespace rend
{

class RenderPass;
class ShaderSet;

struct PipelineInfo
{
    // Input Assembly State
    Topology topology{ Topology::TRIANGLE_LIST };
    bool     primitive_restart{ false };

    // Tessellation State
    uint32_t patch_control_points{ 0 };

    uint32_t viewport_info_count{ 0 };
    uint32_t scissor_info_count{ 0 };

    RasteriserInfo     rasteriser_info{};
    MultisamplingInfo  multisampling_info{};
    DepthStencilInfo   depth_stencil_info{};
    ColourBlendingInfo colour_blending_info{};
    DynamicStates      dynamic_states{ (uint32_t)DynamicState::NONE };

    ShaderSet* shader_set{ nullptr };

    // DYNAMIC RENDERING
    std::array<Format, constants::max_framebuffer_attachments> colour_attachment_formats;
    uint32_t colour_attachment_formats_count{ 0 };
    Format depth_format{ Format::INVALID };
    Format stencil_format{ Format::INVALID };
};

class REND_API Pipeline : public GPUResource, public RendObject
{
public:
    Pipeline(const std::string& name, const PipelineInfo& info);
    virtual ~Pipeline(void) = default;
    Pipeline(const Pipeline&) = delete;
    Pipeline(Pipeline&&) = delete;
    Pipeline& operator=(const Pipeline&) = delete;
    Pipeline& operator=(Pipeline&&) = delete;

    [[nodiscard]] const ShaderSet& get_shader_set(void) const;

    const PipelineInfo& pipeline_info(void) const;

private:
    PipelineInfo _info{};
};

}

#endif
