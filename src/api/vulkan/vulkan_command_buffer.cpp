#include "rend/api/vulkan/vulkan_command_buffer.h"

#include "rend/api/vulkan/vulkan_buffer.h"
#include "rend/api/vulkan/vulkan_descriptor_set.h"
#include "rend/api/vulkan/vulkan_framebuffer.h"
#include "rend/api/vulkan/vulkan_helper_funcs.h"
#include "rend/api/vulkan/vulkan_pipeline.h"
#include "rend/api/vulkan/vulkan_pipeline_layout.h"
#include "rend/api/vulkan/vulkan_render_pass.h"
#include "rend/api/vulkan/vulkan_texture.h"

#include "rend/api/vulkan/vulkan_buffer_info.h"
#include "rend/api/vulkan/vulkan_descriptor_set_info.h"
#include "rend/api/vulkan/vulkan_image_info.h"

#include "rend/core/command_buffer.h"
#include "rend/core/descriptor_set.h"
#include "rend/core/draw_item.h"
#include "rend/core/gpu_buffer.h"
#include "rend/core/gpu_texture.h"
#include "rend/core/logging/log_defs.h"
#include "rend/core/logging/log_manager.h"
#include "rend/core/rend_defs.h"
#include "rend/core/rend_constants.h"

#include <array>
#include <string>
#include <vector>

using namespace rend;

VulkanCommandBuffer::VulkanCommandBuffer(const std::string& name, VkCommandBuffer vk_handle)
    :
        CommandBuffer(name),
        _vk_handle(vk_handle)
{
}

CommandBufferState VulkanCommandBuffer::get_state(void) const
{
    return _state;
}

VkCommandBuffer VulkanCommandBuffer::vk_handle(void) const
{
    return _vk_handle;
}

void VulkanCommandBuffer::bind_descriptor_sets(PipelineBindPoint bind_point, const PipelineLayout& pipeline_layout, const std::array<const DescriptorSet*, DescriptorUpdateRate::Count> descriptor_sets)
{
    VkPipelineBindPoint vk_bind_point   = vulkan_helpers::convert_pipeline_bind_point(bind_point);
    const auto& vk_pipeline_layout = static_cast<const VulkanPipelineLayout&>(pipeline_layout).vk_handle();
    uint32_t first_set = descriptor_sets.front()->get_update_rate();

    std::array<VkDescriptorSet, DescriptorUpdateRate::Count> vk_descriptor_sets{};
    uint32_t count = 0;

    for (size_t i = 0; i < descriptor_sets.size(); ++i)
    {
        if (descriptor_sets[i] != nullptr)
        {
            const auto& desc_set_info = static_cast<const VulkanDescriptorSet*>(descriptor_sets[i])->vk_set_info();
            vk_descriptor_sets[i] = desc_set_info.set;
            ++count;
        }

        m_bound_descriptor_sets[i] = descriptor_sets[i];
    }

    vkCmdBindDescriptorSets(_vk_handle, vk_bind_point, vk_pipeline_layout, first_set, count, vk_descriptor_sets.data(), 0, nullptr);

    m_bound_pipeline_layout = &pipeline_layout;
}

void VulkanCommandBuffer::bind_descriptor_set(PipelineBindPoint bind_point, const PipelineLayout& pipeline_layout, const DescriptorSet& descriptor_set)
{
    auto update_rate = descriptor_set.get_update_rate();
    if (m_bound_descriptor_sets[update_rate] == &descriptor_set)
    {
        return;
    }

    auto vk_bind_point = vulkan_helpers::convert_pipeline_bind_point(bind_point);
    const auto& vk_pipeline_layout = static_cast<const VulkanPipelineLayout&>(pipeline_layout).vk_handle();
    auto vk_descriptor_set = static_cast<const VulkanDescriptorSet&>(descriptor_set).vk_set_info().set;

    vkCmdBindDescriptorSets(_vk_handle, vk_bind_point, vk_pipeline_layout, descriptor_set.get_update_rate(), 1, &vk_descriptor_set, 0, nullptr);

    m_bound_descriptor_sets[update_rate] = &descriptor_set;
}

void VulkanCommandBuffer::bind_pipeline(PipelineBindPoint bind_point, const Pipeline& pipeline)
{
    if (m_bound_pipeline == &pipeline)
    {
        return;
    }

    VkPipeline vk_pipeline = static_cast<const VulkanPipeline&>(pipeline).vk_handle();
    vkCmdBindPipeline(_vk_handle, vulkan_helpers::convert_pipeline_bind_point(bind_point), vk_pipeline);
}

void VulkanCommandBuffer::bind_vertex_buffer(const GPUBuffer& vertex_buffer)
{
    core::logging::LogManager::write(core::logging::C_RENDERER_LOG_CHANNEL_NAME, "COMMAND BUFFER | " + name() + " | Binding vertex buffer: " + vertex_buffer.name());

    //TODO: Update to bind more than 1 buffer
    //TODO: Handle non-0 offsets
    //TODO: Handle non-0 first binding
    VkDeviceSize offset = 0;
    const auto& vertex_buffer_info = static_cast<const VulkanBuffer&>(vertex_buffer).vk_buffer_info();

    vkCmdBindVertexBuffers(_vk_handle, 0, 1, &vertex_buffer_info.buffer, &offset);
}

void VulkanCommandBuffer::bind_index_buffer(const GPUBuffer& index_buffer)
{
    core::logging::LogManager::write(core::logging::C_RENDERER_LOG_CHANNEL_NAME, "COMMAND BUFFER | " + name() + " | Binding index buffer: " + index_buffer.name());

    //TODO: Handle non-0 offsets
    VkDeviceSize offset = 0;
    const auto& index_buffer_info = static_cast<const VulkanBuffer&>(index_buffer).vk_buffer_info();

    vkCmdBindIndexBuffer(_vk_handle, index_buffer_info.buffer, offset, VK_INDEX_TYPE_UINT32);
}

void VulkanCommandBuffer::blit(const GPUTexture& src, const GPUTexture& dst)
{
    const auto& src_image_info = static_cast<const VulkanTexture&>(src).vk_image_info();
    const auto& dst_image_info = static_cast<const VulkanTexture&>(dst).vk_image_info();

    VkImageBlit blit;
    blit.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    blit.srcSubresource.mipLevel = 1;
    blit.srcSubresource.baseArrayLayer = 0;
    blit.srcSubresource.layerCount = 1;
    blit.srcOffsets[0] = { .x = 0, .y = 0, .z = 0 };
    blit.srcOffsets[1] = { .x = static_cast<int32_t>(src.width()), .y = static_cast<int32_t>(src.height()), .z = 0 };

    blit.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    blit.dstSubresource.mipLevel = 1;
    blit.dstSubresource.baseArrayLayer = 0;
    blit.dstSubresource.layerCount = 1;
    blit.dstOffsets[0] = { .x = 0, .y = 0, .z = 0 };
    blit.dstOffsets[1] = { .x = static_cast<int32_t>(dst.width()), .y = static_cast<int32_t>(dst.height()), .z = 0 };

    vkCmdBlitImage(
        _vk_handle,
        src_image_info.image,
        vulkan_helpers::convert_image_layout(src.layout()),
        dst_image_info.image,
        vulkan_helpers::convert_image_layout(dst.layout()),
        1,
        &blit,
        VK_FILTER_LINEAR
    );
}

void VulkanCommandBuffer::copy(const GPUBuffer& src, const GPUBuffer& dst, const BufferBufferCopyInfo& info)
{
    VkBufferCopy copy =
    {
        .srcOffset = info.src_offset,
        .dstOffset = info.dst_offset,
        .size      = info.size_bytes
    };

    const auto& src_buffer_info = static_cast<const VulkanBuffer&>(src).vk_buffer_info();
    const auto& dst_buffer_info = static_cast<const VulkanBuffer&>(dst).vk_buffer_info();

    vkCmdCopyBuffer(_vk_handle, src_buffer_info.buffer, dst_buffer_info.buffer, 1, &copy);
}

void VulkanCommandBuffer::copy(const GPUBuffer& src, const GPUTexture& dst, const BufferImageCopyInfo& info)
{
    VkBufferImageCopy copy =
    {
        .bufferOffset           = info.buffer_offset,
        .bufferRowLength        = info.buffer_width,
        .bufferImageHeight      = info.buffer_height,
        .imageSubresource       =
            {
                .aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
                .mipLevel       = info.mip_level,
                .baseArrayLayer = info.base_layer,
                .layerCount     = info.layer_count
            },
        .imageOffset            = { .x = info.image_offset_x, .y = info.image_offset_y, .z = info.image_offset_z },
        .imageExtent            = VkExtent3D{ .width = info.image_width, .height = info.image_height, .depth = info.image_depth }
    };

    const auto& buffer_info = static_cast<const VulkanBuffer&>(src).vk_buffer_info();
    const auto& image_info  = static_cast<const VulkanTexture&>(dst).vk_image_info();

    vkCmdCopyBufferToImage(
        _vk_handle,
        buffer_info.buffer,
        image_info.image,
        vulkan_helpers::convert_image_layout(info.image_layout),
        1,
        &copy
    );
}

void VulkanCommandBuffer::copy(const GPUTexture& src, const GPUTexture& dst, const ImageImageCopyInfo& info)
{
    const auto& src_info = static_cast<const VulkanTexture&>(src).vk_image_info();
    const auto& dst_info = static_cast<const VulkanTexture&>(dst).vk_image_info();
    VkImageCopy copy = vulkan_helpers::convert_image_copy(info);

    vkCmdCopyImage(
        _vk_handle,
        src_info.image,
        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        dst_info.image,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        1,
        &copy
    );
}

void VulkanCommandBuffer::draw(uint32_t vertex_count, uint32_t instance_count, uint32_t first_vertex, uint32_t first_instance)
{
    core::logging::LogManager::write(core::logging::C_RENDERER_LOG_CHANNEL_NAME, "COMMAND BUFFER | " + name() + " | Draw");
    vkCmdDraw(_vk_handle, vertex_count, instance_count, first_vertex, first_instance);
}

void VulkanCommandBuffer::draw_indexed(uint32_t index_count, uint32_t instance_count, uint32_t first_index, int32_t vertex_offset, uint32_t first_instance)
{
    core::logging::LogManager::write(core::logging::C_RENDERER_LOG_CHANNEL_NAME, "COMMAND BUFFER | " + name() + " | Draw indexed");
    vkCmdDrawIndexed(_vk_handle, index_count, instance_count, first_index, vertex_offset, first_instance);
}

void VulkanCommandBuffer::push_constant(const PipelineLayout& layout, ShaderStages stages, uint32_t offset, size_t size, const void* data)
{
    VkPipelineLayout vk_layout = static_cast<const VulkanPipelineLayout&>(layout).vk_handle();
    VkShaderStageFlags shader_stage_flags = vulkan_helpers::convert_shader_stages(stages);
    vkCmdPushConstants(_vk_handle, vk_layout, shader_stage_flags, offset, static_cast<uint32_t>(size), data);
}

void VulkanCommandBuffer::transition_image(GPUTexture& texture, PipelineStages src_stages, PipelineStages dst_stages, ImageLayout new_layout) const
{
    transition_image(texture, texture.layout(), texture.mips(), texture.layers(), src_stages, dst_stages, new_layout);
    texture.layout(new_layout);
}

void VulkanCommandBuffer::transition_image(
    GPUTexture& texture,
    ImageLayout layout,
    uint32_t mips,
    uint32_t layers,
    PipelineStages src_stages,
    PipelineStages dst_stages,
    ImageLayout new_layout) const
{
    ImageMemoryBarrier image_memory_barrier{};
    image_memory_barrier.old_layout = layout;
    image_memory_barrier.new_layout = new_layout;
    image_memory_barrier.image = &texture;
    image_memory_barrier.mip_level_count = mips;
    image_memory_barrier.layers_count = layers;

    PipelineBarrierInfo barrier_info{};
    barrier_info.src_stages = src_stages;
    barrier_info.dst_stages = dst_stages;
    barrier_info.image_memory_barriers = &image_memory_barrier;
    barrier_info.image_memory_barrier_count = 1;

    switch(layout)
    {
        case ImageLayout::UNDEFINED:
            image_memory_barrier.src_accesses = MemoryAccess::NO_ACCESS; break;
        //case VK_IMAGE_LAYOUT_PREINITIALIZED:
        //    barrier.srcAccessMask = VK_ACCESS_HOST_WRITE_BIT; break;
        case ImageLayout::COLOUR_ATTACHMENT:
            image_memory_barrier.src_accesses = MemoryAccess::COLOUR_ATTACHMENT_WRITE; break;
        case ImageLayout::DEPTH_STENCIL_ATTACHMENT:
        //case VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL:
            image_memory_barrier.src_accesses = MemoryAccess::DEPTH_STENCIL_ATTACHMENT_WRITE; break;
        case ImageLayout::TRANSFER_SRC:
            image_memory_barrier.src_accesses = MemoryAccess::TRANSFER_READ; break;
        case ImageLayout::TRANSFER_DST:
            image_memory_barrier.src_accesses = MemoryAccess::TRANSFER_WRITE; break;
        case ImageLayout::SHADER_READ_ONLY:
            image_memory_barrier.src_accesses = MemoryAccess::SHADER_READ; break;
        case ImageLayout::PRESENT:
            image_memory_barrier.src_accesses = MemoryAccess::MEMORY_READ; break;
        default:
            return;
    }

    switch(new_layout)
    {
        case ImageLayout::COLOUR_ATTACHMENT:
            image_memory_barrier.dst_accesses = MemoryAccess::COLOUR_ATTACHMENT_WRITE; break;
        case ImageLayout::DEPTH_STENCIL_ATTACHMENT:
            image_memory_barrier.dst_accesses = MemoryAccess::DEPTH_STENCIL_ATTACHMENT_WRITE; break;
        case ImageLayout::TRANSFER_SRC:
            image_memory_barrier.dst_accesses = MemoryAccess::TRANSFER_READ; break;
        case ImageLayout::TRANSFER_DST:
            image_memory_barrier.dst_accesses = MemoryAccess::TRANSFER_WRITE; break;
        case ImageLayout::SHADER_READ_ONLY:
            if(image_memory_barrier.src_accesses == 0)
            {
                image_memory_barrier.src_accesses= MemoryAccess::HOST_WRITE | MemoryAccess::TRANSFER_WRITE;
            }
            image_memory_barrier.dst_accesses = MemoryAccess::SHADER_READ;
            break;
        case ImageLayout::PRESENT:
        //case VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR:
            image_memory_barrier.dst_accesses = MemoryAccess::MEMORY_READ; break;
        default:
            return;
    }

    pipeline_barrier(barrier_info);
}

void VulkanCommandBuffer::reset(void)
{
    core::logging::LogManager::write(core::logging::C_RENDERER_LOG_CHANNEL_NAME, "COMMAND BUFFER | " + name() + " | Reset");
    vkResetCommandBuffer(_vk_handle, 0);
    _state = CommandBufferState::INITIAL;
}

void VulkanCommandBuffer::set_viewport(const ViewportInfo& viewport)
{
    VkViewport vk_viewport =
    {
        .x = viewport.x,
        .y = viewport.y,
        .width = viewport.width,
        .height = viewport.height,
        .minDepth = viewport.min_depth,
        .maxDepth = viewport.max_depth
    };

    vkCmdSetViewport(_vk_handle, 0, 1, &vk_viewport);
}

void VulkanCommandBuffer::set_viewports(const std::vector<ViewportInfo>& viewports)
{
    std::array<VkViewport, 4> vk_viewports{};
    for(size_t i = 0; i < viewports.size(); ++i)
    {
        vk_viewports[i].x        = viewports[i].x;
        vk_viewports[i].y        = viewports[i].y;
        vk_viewports[i].width    = viewports[i].width;
        vk_viewports[i].height   = viewports[i].height;
        vk_viewports[i].minDepth = viewports[i].min_depth;
        vk_viewports[i].maxDepth = viewports[i].max_depth;
    }

    vkCmdSetViewport(_vk_handle, 0, static_cast<uint32_t>(viewports.size()), vk_viewports.data());
}

void VulkanCommandBuffer::set_scissor(const ViewportInfo& scissor)
{
    VkRect2D vk_scissor =
    {
        .offset = { static_cast<int32_t>(scissor.x), static_cast<int32_t>(scissor.y) },
        .extent = { static_cast<uint32_t>(scissor.width), static_cast<uint32_t>(scissor.height) }
    };

    vkCmdSetScissor(_vk_handle, 0, 1, &vk_scissor);
}

void VulkanCommandBuffer::set_scissors(const std::vector<ViewportInfo>& scissors)
{
    std::array<VkRect2D, 4> vk_scissors{};
    for(size_t i = 0; i < scissors.size(); ++i)
    {
        vk_scissors[i].offset.x      = static_cast<int32_t>(scissors[i].x);
        vk_scissors[i].offset.y      = static_cast<int32_t>(scissors[i].y);
        vk_scissors[i].extent.width  = static_cast<uint32_t>(scissors[i].width);
        vk_scissors[i].extent.height = static_cast<uint32_t>(scissors[i].height);
    }

    vkCmdSetScissor(_vk_handle, 0, static_cast<uint32_t>(scissors.size()), vk_scissors.data());
}

bool VulkanCommandBuffer::begin(void)
{
    if(_state != CommandBufferState::INITIAL)
    {
        return false;
    }

    core::logging::LogManager::write(core::logging::C_RENDERER_LOG_CHANNEL_NAME, "COMMAND BUFFER | " + name() + " | Begin");

    VkCommandBufferBeginInfo info =
    {
        .sType            = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .pNext            = nullptr,
        .flags            = 0,
        .pInheritanceInfo = nullptr
    };

    vkBeginCommandBuffer(_vk_handle, &info);

    _state = CommandBufferState::RECORDING;

    return true;
}

void VulkanCommandBuffer::end(void)
{
    core::logging::LogManager::write(core::logging::C_RENDERER_LOG_CHANNEL_NAME, "COMMAND BUFFER | " + name() + " | End");
    vkEndCommandBuffer(_vk_handle);
    _state = CommandBufferState::EXECUTABLE;
}

void VulkanCommandBuffer::begin_render_pass(const RenderPass& render_pass, const PerPassData& per_pass_data) const
{
    std::array<VkClearValue, 2> vk_clear_values;
    vk_clear_values[0].color = { { per_pass_data.colour_clear.r, per_pass_data.colour_clear.g, per_pass_data.colour_clear.b, per_pass_data.colour_clear.a } };
    vk_clear_values[1].depthStencil = { .depth = per_pass_data.depth_clear.depth, .stencil = per_pass_data.depth_clear.stencil };

    VkRect2D vk_render_area{};
    vk_render_area.extent.width  = per_pass_data.render_area.w;
    vk_render_area.extent.height = per_pass_data.render_area.h;

    std::array<VkImageView, rend::constants::max_framebuffer_attachments> vk_image_views;
    for(size_t i = 0; i < per_pass_data.attachments_count; ++i)
    {
        const auto& image_info = static_cast<const VulkanTexture*>(per_pass_data.attachments[i])->vk_image_info();
        vk_image_views[i] = image_info.view;
    }

    VkRenderPassAttachmentBeginInfo attachment_begin_info =
    {
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_ATTACHMENT_BEGIN_INFO,
        .pNext = nullptr,
        .attachmentCount = static_cast<uint32_t>(per_pass_data.attachments_count),
        .pAttachments = vk_image_views.data()
    };

    // TODO Get clear values from Framebuffer per attachment
    VkRenderPassBeginInfo vk_render_pass_begin_info{};
    vk_render_pass_begin_info.sType           = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    vk_render_pass_begin_info.pNext           = &attachment_begin_info;
    vk_render_pass_begin_info.renderPass      = static_cast<const VulkanRenderPass&>(render_pass).vk_handle();
    vk_render_pass_begin_info.framebuffer     = static_cast<const VulkanFramebuffer*>(per_pass_data.framebuffer)->vk_handle();
    vk_render_pass_begin_info.renderArea      = vk_render_area;
    vk_render_pass_begin_info.clearValueCount = 2;
    vk_render_pass_begin_info.pClearValues    = vk_clear_values.data();

    vkCmdBeginRenderPass(_vk_handle, &vk_render_pass_begin_info, VK_SUBPASS_CONTENTS_INLINE);
}

void VulkanCommandBuffer::end_render_pass(void) const
{
    vkCmdEndRenderPass(_vk_handle);
}

void VulkanCommandBuffer::next_subpass(void) const
{
    vkCmdNextSubpass(_vk_handle, VK_SUBPASS_CONTENTS_INLINE);
}

void VulkanCommandBuffer::pipeline_barrier(const PipelineBarrierInfo& info) const
{
    const int C_BARRIERS_MAX = 64;
    std::array<VkImageMemoryBarrier, C_BARRIERS_MAX> vk_image_memory_barriers;
    for(size_t barrier_idx{ 0 }; barrier_idx < info.image_memory_barrier_count; ++barrier_idx)
    {
        const auto& image_info = static_cast<VulkanTexture*>(info.image_memory_barriers[barrier_idx].image)->vk_image_info();

        vk_image_memory_barriers[barrier_idx].sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        vk_image_memory_barriers[barrier_idx].pNext               = nullptr;
        vk_image_memory_barriers[barrier_idx].srcAccessMask       = vulkan_helpers::convert_memory_accesses(info.image_memory_barriers[barrier_idx].src_accesses);
        vk_image_memory_barriers[barrier_idx].dstAccessMask       = vulkan_helpers::convert_memory_accesses(info.image_memory_barriers[barrier_idx].dst_accesses);
        vk_image_memory_barriers[barrier_idx].oldLayout           = vulkan_helpers::convert_image_layout(info.image_memory_barriers[barrier_idx].old_layout);
        vk_image_memory_barriers[barrier_idx].newLayout           = vulkan_helpers::convert_image_layout(info.image_memory_barriers[barrier_idx].new_layout);
        vk_image_memory_barriers[barrier_idx].srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        vk_image_memory_barriers[barrier_idx].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        vk_image_memory_barriers[barrier_idx].image               = image_info.image;
        vk_image_memory_barriers[barrier_idx].subresourceRange    =
        {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .baseMipLevel   = info.image_memory_barriers[barrier_idx].base_mip_level,
            .levelCount     = info.image_memory_barriers[barrier_idx].mip_level_count,
            .baseArrayLayer = info.image_memory_barriers[barrier_idx].base_layer,
            .layerCount     = info.image_memory_barriers[barrier_idx].layers_count
        };
    }

    vkCmdPipelineBarrier(
       _vk_handle,
       vulkan_helpers::convert_pipeline_stages(info.src_stages),
       vulkan_helpers::convert_pipeline_stages(info.dst_stages),
       VK_DEPENDENCY_BY_REGION_BIT,
       0, nullptr,
       0, nullptr,
       info.image_memory_barrier_count, vk_image_memory_barriers.data()
    );
}
