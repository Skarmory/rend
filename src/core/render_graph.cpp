#include "rend/core/render_graph.h"

#include "rend/core/barrier.h"
#include "rend/core/command_buffer.h"
#include "rend/core/frame.h"
#include "rend/core/gpu_texture.h"
#include "rend/core/render_pass.h"
#include "rend/core/renderer.h"
#include "rend/core/resource_usage.h"
#include "rend/core/logging/log_defs.h"
#include "rend/core/logging/log_manager.h"

#include <cassert>

using namespace rend;

namespace
{
    // e.g. "backbuffer: ACQUIRE -> COLOUR_ATTACHMENT_WRITE (discard)"
    std::string barrier_to_string(const ResourceBarrier& barrier)
    {
        std::string str = barrier.resource_name + ": " + std::string(rend::to_string(barrier.src_access)) + " -> " + std::string(rend::to_string(barrier.dst_access));
        if (barrier.discard_content)
        {
            str += " (discard)";
        }

        return str;
    }
}

RenderGraph::RenderGraph(const std::string& name, const RenderGraphInfo& info)
    : 
    m_name(name),
    m_render_passes(info.render_passes),
    m_render_passes_count(info.render_passes_count)
{
    _compile();
}

std::string_view RenderGraph::get_name(void) const
{
    return m_name;
}

std::span<const RenderPass* const> RenderGraph::get_render_passes(void) const
{
    return std::span<const RenderPass* const>(m_render_passes).first(m_render_passes_count);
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
    for (uint32_t pass_idx = 0; pass_idx < m_render_passes_count; ++pass_idx)
    {
        auto& resource_barriers = m_render_pass_barriers[pass_idx];
        _execute_pass_barriers(resource_barriers, *frame_data.draw_cmd);

        auto* render_pass = m_render_passes[pass_idx];
        render_pass->execute(*frame_data.draw_cmd);
    }

    _execute_pass_barriers(m_final_barriers, *frame_data.draw_cmd);
}

void RenderGraph::_compile(void)
{
    std::unordered_map<std::string, ResourceAccess> final_accesses;
    std::unordered_map<std::string, ResourceAccess> current_accesses;

    // Collect final resource accesses in the graph.
    for (const auto& render_pass : get_render_passes())
    {
        auto pass_resources = render_pass->get_resource_usage_infos();
        for (const auto& pass_resource : pass_resources)
        {
            final_accesses[pass_resource.name] = pass_resource.access;
        }
    }

    // Go through render passes, and for each resource see if we need to emit a barrier.
    uint32_t pass_index{ 0 };
    for (const auto& render_pass : get_render_passes())
    {
        auto pass_resources = render_pass->get_resource_usage_infos();
        for (const auto& pass_resource : pass_resources)
        {
            auto is_first_access{ false };
            auto is_backbuffer{ pass_resource.name == constants::C_BACKBUFFER_NAME };
            auto previous_access = ResourceAccess::UNDEFINED;

            if (auto it = current_accesses.find(pass_resource.name); it != current_accesses.end())
            {
                previous_access = it->second;
            }
            else
            {
                previous_access = final_accesses[pass_resource.name];
                is_first_access = true;
            }

            auto previous_access_info = rend::get_access_info(previous_access);
            auto current_access_info = rend::get_access_info(pass_resource.access);

            if (is_first_access ||
                previous_access_info.is_write ||
                current_access_info.is_write ||
                current_access_info.image_layout != previous_access_info.image_layout)
            {
                ResourceBarrier barrier =
                {
                    .resource_name = pass_resource.name,
                    .src_access = previous_access,
                    .dst_access = pass_resource.access,
                    .discard_content = pass_resource.discard_content
                };

                if (is_backbuffer)
                {
                    barrier.src_access = ResourceAccess::ACQUIRE;
                }

                m_render_pass_barriers[pass_index].emplace_back(barrier);
            }

            current_accesses[pass_resource.name] = pass_resource.access;
        }

        ++pass_index;
    }

    auto backbuffer_name = std::string(constants::C_BACKBUFFER_NAME);

    // If backbuffer is in the graph, add a final barrier to transition it to present.
    if (auto it = current_accesses.find(backbuffer_name); it != current_accesses.end())
    {
        m_final_barriers.push_back({
            .resource_name = backbuffer_name,
            .src_access = it->second, 
            .dst_access = ResourceAccess::PRESENT,
            .discard_content = false});
    }

    // Log the compiled barriers, so the graph's decisions can be checked in the renderer log.
    const std::string log_prefix = "RENDER GRAPH | " + m_name + " | ";

    pass_index = 0;
    for (const auto* render_pass : get_render_passes())
    {
        for (const auto& barrier : m_render_pass_barriers[pass_index])
        {
            core::logging::LogManager::write(core::logging::C_RENDERER_LOG_CHANNEL_NAME, log_prefix + "before '" + std::string(render_pass->get_name()) + "': " + barrier_to_string(barrier));
        }

        ++pass_index;
    }

    for (const auto& barrier : m_final_barriers)
    {
        core::logging::LogManager::write(core::logging::C_RENDERER_LOG_CHANNEL_NAME, log_prefix + "final: " + barrier_to_string(barrier));
    }
}

void RenderGraph::_execute_pass_barriers(std::span<ResourceBarrier> resource_barriers, CommandBuffer& cmd) const
{
    if (resource_barriers.size() == 0)
    {
        return;
    }

    assert(resource_barriers.size() <= constants::max_resource_usages_per_pass && "Execute pass barriers: too many resources.");

    const auto& rr = Renderer::get_instance();
    std::array<ImageMemoryBarrier, constants::max_resource_usages_per_pass> image_barriers{};

    for (int i = 0; i < resource_barriers.size(); ++i)
    {
        const auto& resource_barrier = resource_barriers[i];
        auto* texture = rr.get_texture(resource_barrier.resource_name);
        auto src_access_info = get_access_info(resource_barrier.src_access);
        auto dst_access_info = get_access_info(resource_barrier.dst_access);

        assert(texture != nullptr && "Execute pass barriers: null texture.");

        image_barriers[i] =
        {
            .src_stages = src_access_info.pipeline_stages,
            .dst_stages = dst_access_info.pipeline_stages,
            .src_accesses = src_access_info.is_write ? src_access_info.memory_accesses : MemoryAccess::NO_ACCESS,
            .dst_accesses = dst_access_info.memory_accesses,
            .old_layout = resource_barrier.discard_content ? ImageLayout::UNDEFINED : src_access_info.image_layout,
            .new_layout = dst_access_info.image_layout,
            .image = texture,
            .mip_level_count = texture->mips(),
            .base_mip_level = 0,
            .layers_count = texture->layers(),
            .base_layer = 0
        };
    }

    PipelineBarrierInfo barrier_info
    {
        .image_memory_barriers = image_barriers.data(),
        .image_memory_barrier_count = static_cast<uint32_t>(resource_barriers.size())
    };

    cmd.pipeline_barrier(barrier_info);
}
