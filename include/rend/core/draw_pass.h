#ifndef REND_CORE_DRAW_PASS_H
#define REND_CORE_DRAW_PASS_H

#include "rend/rend_api.h"
#include "rend/core/rend_defs.h"
#include "rend/core/gpu_resource.h"
#include "rend/core/rend_object.h"

#include <array>
#include <optional>
#include <span>
#include <stdint.h>
#include <string>
#include <vector>

namespace rend
{

class CommandBuffer;
class Pipeline;
class RenderPass;
struct PerPassData;

struct DrawPassInfo
{
    RenderPass* render_pass{ nullptr };
    Pipeline* pipeline{ nullptr };
    ShaderSet* shader_set{ nullptr };
};

// This is the implementation of a Render Pass.
class REND_API DrawPass final : public GPUResource, public RendObject
{
    public:
        DrawPass(const std::string& name, const DrawPassInfo& info);
        ~DrawPass(void) = default;

        DrawPass(const DrawPass&) = delete;
        DrawPass& operator=(const DrawPass&) = delete;

        DrawPass(DrawPass&&) = default;
        DrawPass& operator=(DrawPass&&) = delete;

        const ShaderSet& get_shader_set(void) const;
        RenderPass& get_render_pass(void) const;
        const Pipeline& get_pipeline(void) const;

    private:
        RenderPass* m_render_pass{ nullptr };
        Pipeline* m_pipeline{ nullptr };
        ShaderSet* m_shader_set{ nullptr };
};

}

#endif
