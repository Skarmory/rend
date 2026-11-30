#include "rend/core/draw_pass.h"

#include "rend/core/renderer.h"
#include "rend/core/render_pass.h"
#include "rend/core/sub_pass.h"

#include "rend/core/logging/log_defs.h"
#include "rend/core/logging/log_helper_funcs.h"
#include "rend/core/logging/log_manager.h"

#include <cstddef>

using namespace rend;

DrawPass::DrawPass(const std::string& name, const DrawPassInfo& info)
    :
    GPUResource(name),
    m_render_pass(info.render_pass),
    m_pipeline(info.pipeline),
    m_shader_set(info.shader_set)
{
}

const ShaderSet& DrawPass::get_shader_set(void) const
{
    return *m_shader_set;
}

RenderPass& DrawPass::get_render_pass(void) const
{
    return *m_render_pass;
}

const Pipeline& DrawPass::get_pipeline(void) const
{
    return *m_pipeline;
}
