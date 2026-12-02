#ifndef REND_CORE_RENDER_GRAPH_H
#define REND_CORE_RENDER_GRAPH_H

#pragma once

#include "rend_constants.h"
#include "rend_object.h"

#include <array>
#include <string>
#include <string_view>

namespace rend
{
    class RenderPass;
    struct FrameData;

    // TODO: This is just a basic render pass holder right now. Eventually, we need it to have functionality to
    //       manage resource write/reading across passes.

    struct RenderGraphInfo
    {
        std::array<RenderPass*, constants::max_render_graph_passes> render_passes{};
        uint32_t render_passes_count{ 0 };
    };

    class RenderGraph : public RendObject
    {
    /* methods */
    public:
        RenderGraph(const std::string& name, const RenderGraphInfo& info);
        ~RenderGraph(void) = default;

        std::string_view get_name(void) const;
        void on_frame_begin(void);
        void execute(const FrameData& frame_data);

    /* members */
    private:
        std::string m_name;
        std::array<RenderPass*, constants::max_render_graph_passes> m_render_passes{};
        uint32_t m_render_passes_count{ 0 };
    };
}

#endif
