#include "rend/core/render_graph.h"

#include "rend/core/frame.h"
#include "rend/core/render_pass.h"

using namespace rend;

RenderGraph::RenderGraph(const std::string& name, const RenderGraphInfo& info)
    : 
    m_name(name),
    m_render_passes(info.render_passes),
    m_render_passes_count(info.render_passes_count)
{
}

std::string_view RenderGraph::get_name(void) const
{
    return m_name;
}

void RenderGraph::on_frame_begin(void) 
{
    for (int i = 0; i < m_render_passes_count; ++i)
    {
        auto* render_pass = m_render_passes[i];
        render_pass->on_frame_begin();
    }
}

void RenderGraph::execute(const FrameData& frame_data)
{
    for (int i = 0; i < m_render_passes_count; ++i)
    {
        auto* render_pass = m_render_passes[i];
        render_pass->execute(*frame_data.draw_cmd);
    }
}
