#include "rend/core/render_pass.h"

#include "rend/core/descriptor_set.h"
#include "rend/core/draw_pass.h"
#include "rend/core/renderer.h"
#include "rend/core/gpu_buffer.h"
#include "rend/core/gpu_texture.h"
#include "rend/core/command_buffer.h"

#include <cassert>
#include <sstream>
#include <stdexcept>

using namespace rend;

RenderPass::RenderPass(const std::string& name, const RenderPassInfo& info)
    :
    m_name(name),
    m_colour_attachment_infos(info.colour_attachment_info),
    m_depth_attachment_info(info.depth_attachment_info),
    m_colour_attachment_infos_count(info.colour_attachment_info_count)
{
    m_draw_items.reserve(128);

    for (uint32_t i = 0; i < m_colour_attachment_infos_count; ++i)
    {
        const auto& attach_info = m_colour_attachment_infos[i];
        _add_resource_usage(
            attach_info.name,
            rend::get_colour_attachment_access(attach_info.load_op),
            attach_info.discards_content());
    }

    if (m_depth_attachment_info)
    {
        _add_resource_usage(
            m_depth_attachment_info->name,
            rend::get_depth_attachment_access(m_depth_attachment_info->is_readonly),
            m_depth_attachment_info->discards_content());
    }

    for (uint32_t i = 0; i < info.resource_usage_infos_count; ++i)
    {
        // Explicit resource usage should not discard content.
        const auto& usage_info = info.resource_usage_infos[i];
        _add_resource_usage(usage_info.name, usage_info.access, false);
    }

    // A pass only needs its own descriptor set if it has pass-specific resources (e.g. a shadow map it samples).
    if (info.descriptor_set_layout == nullptr)
    {
        assert(info.descriptors_count == 0);
        return;
    }

    auto& renderer = Renderer::get_instance();

    std::stringstream sstream;
    sstream << m_name << " descriptor set";

    m_descriptor_set = renderer.create_descriptor_set(sstream.str(), *info.descriptor_set_layout);
    for (int i = 0; i < info.descriptors_count; ++i)
    {
        m_descriptor_set->bind_resource(info.descriptors[i]);
    }

    m_descriptor_set->write_bindings();
}

void RenderPass::_add_resource_usage(const std::string& name, ResourceAccess access, bool should_discard_content)
{
    if (m_resource_usage_infos_count >= m_resource_usage_infos.size())
    {
        assert(false && "RenderPass has more resource usages than max_resource_usages_per_pass");
        throw std::runtime_error("RenderPass '" + m_name + "' has more resource usages than max_resource_usages_per_pass");
    }

    for (auto& usage : get_resource_usage_infos())
    {
        if (usage.name == name)
        {
            assert(false && "Duplicate resource usage in render pass");
            throw std::runtime_error("Duplicate resource usage in render pass: '" + name + "'");
        }
    }

    m_resource_usage_infos[m_resource_usage_infos_count] =
    {
        .name = name,
        .access = access,
        .discard_content = should_discard_content
    };

    ++m_resource_usage_infos_count;
}

std::string_view RenderPass::get_name(void) const
{
    return m_name;
}

std::span<const ResourceUsageInfo> RenderPass::get_resource_usage_infos(void) const
{
    return std::span<const ResourceUsageInfo>(m_resource_usage_infos).first(m_resource_usage_infos_count);
}

void RenderPass::add_draw_item(const DrawItem& draw_item, const DrawPass& draw_pass)
{
    m_draw_items.emplace_back(draw_item, &draw_pass);
}

void RenderPass::on_frame_begin(void)
{
    m_draw_items.clear();
}

void RenderPass::execute(CommandBuffer& cmd) const
{
    // Dynamic rendering has no render pass to change image layouts for us, so do it explicitly.
    _transition_attachments(cmd);

    auto pass_data = _construct_per_pass_data();
    cmd.begin_render(pass_data);

    for (auto& queued_item : m_draw_items)
    {
        cmd.bind_pipeline(PipelineBindPoint::GRAPHICS, queued_item.draw_pass->get_pipeline());

        ViewportInfo viewport =
        {
            .x = 0,
            .y = 0,
            .width = static_cast<float>(pass_data.render_area.w),
            .height = static_cast<float>(pass_data.render_area.h),
            .min_depth = 0.0f,
            .max_depth = 1.0f
        };

        cmd.set_viewport(viewport);
        cmd.set_scissor(viewport);

        // Bind the descriptors. Each set binds at the index of its update rate.
        auto& material_set = queued_item.draw_item.material->get_descriptor_set();
        auto& view_set = queued_item.draw_item.view->get_descriptor_set();
        auto& pipeline_layout = queued_item.draw_pass->get_shader_set().get_pipeline_layout();
        cmd.bind_descriptor_set(PipelineBindPoint::GRAPHICS, pipeline_layout, view_set);
        if (m_descriptor_set != nullptr)
        {
            cmd.bind_descriptor_set(PipelineBindPoint::GRAPHICS, pipeline_layout, *m_descriptor_set);
        }
        cmd.bind_descriptor_set(PipelineBindPoint::GRAPHICS, pipeline_layout, material_set);

        auto* draw_item = &queued_item.draw_item;
        cmd.push_constant(pipeline_layout, draw_item->per_draw_data.stages, 0, draw_item->per_draw_data.bytes, draw_item->per_draw_data.data);

        auto* mesh = draw_item->mesh;
        auto* vertex_buffer = mesh->get_vertex_buffer();
        auto* index_buffer = mesh->get_index_buffer();

        cmd.bind_vertex_buffer(*vertex_buffer);

        if (index_buffer != nullptr)
        {
            cmd.bind_index_buffer(*index_buffer);
            cmd.draw_indexed(index_buffer->elements_count(), 1, 0, 0, 0);
        }
        else
        {
            cmd.draw(vertex_buffer->elements_count(), 1, 0, 0);
        }
    }

    cmd.end_render();
}

// TODO: Move this into the render graph once it tracks resource usage across passes.
void RenderPass::_transition_attachments(CommandBuffer& cmd) const
{
    auto& renderer = Renderer::get_instance();

    // Colour: the swapchain acquire semaphore waits at colour output, so start the barrier there to chain with it.
    for (uint32_t colour_target_idx = 0; colour_target_idx < m_colour_attachment_infos_count; ++colour_target_idx)
    {
        auto* texture = renderer.get_texture(m_colour_attachment_infos[colour_target_idx].name);
        cmd.transition_image(
            *texture,
            PipelineStage::PIPELINE_STAGE_COLOUR_OUTPUT,
            PipelineStage::PIPELINE_STAGE_COLOUR_OUTPUT,
            ImageLayout::COLOUR_ATTACHMENT);
    }

    // Depth: also orders this frame's depth writes after the previous frame's, as the depth target is shared.
    if (m_depth_attachment_info)
    {
        const PipelineStages depth_stages = PipelineStage::PIPELINE_STAGE_EARLY_FRAGMENT_TEST | PipelineStage::PIPELINE_STAGE_LATE_FRAGMENT_TEST;
        auto* texture = renderer.get_texture(m_depth_attachment_info->name);
        cmd.transition_image(*texture, depth_stages, depth_stages, ImageLayout::DEPTH_STENCIL_ATTACHMENT);
    }
}

PerPassData RenderPass::_construct_per_pass_data() const
{
    auto& renderer = Renderer::get_instance();

    PerPassData per_pass_data =
    {
        .colour_attachment_count = m_colour_attachment_infos_count
    };

    GPUTexture* texture = nullptr;
    for (int colour_target_idx = 0; colour_target_idx < m_colour_attachment_infos_count; ++colour_target_idx)
    {
        auto& attachment_info = m_colour_attachment_infos[colour_target_idx];
        texture = renderer.get_texture(attachment_info.name);

        per_pass_data.colour_attachments[colour_target_idx] =
        {
            .texture = texture,
            .load_op = attachment_info.load_op,
            .store_op = attachment_info.store_op,
            .colour_clear_value = attachment_info.colour_clear_value,
        };

    }

    if (m_depth_attachment_info)
    {
        texture = renderer.get_texture(m_depth_attachment_info->name);

        per_pass_data.depth_attachment =
        {
            .texture = texture,
            .load_op = m_depth_attachment_info->load_op,
            .store_op = m_depth_attachment_info->store_op,
            .depth_stencil_clear = m_depth_attachment_info->depth_stencil_clear
        };
    }

    per_pass_data.render_area =
    {
        .w = texture->width(),
        .h = texture->height()
    };

    return per_pass_data;
}
