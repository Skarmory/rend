#ifndef REND_CORE_RENDER_GRAPH_H
#define REND_CORE_RENDER_GRAPH_H

#pragma once

#include "rend/core/rend_constants.h"
#include "rend/core/rend_object.h"
#include "rend/core/barrier.h"

#include <array>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>

namespace rend
{
    class CommandBuffer;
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
        std::span<const RenderPass* const> get_render_passes(void) const;
        void on_frame_begin(void);
        void execute(const FrameData& frame_data);

    /* methods*/
    private:
        void _compile(void);
        void _execute_pass_barriers(std::span<ResourceBarrier> resource_barriers, CommandBuffer& cmd) const;

    /* members */
    private:
        std::string m_name;
        std::array<RenderPass*, constants::max_render_graph_passes> m_render_passes{};
        uint32_t m_render_passes_count{ 0 };

        std::array<std::vector<ResourceBarrier>, constants::max_render_graph_passes> m_render_pass_barriers{};
        std::vector<ResourceBarrier> m_final_barriers;
    };
}

#endif
