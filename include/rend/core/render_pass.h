#ifndef REND_CORE_RENDER_PASS_H
#define REND_CORE_RENDER_PASS_H

#pragma once

#include "rend/core/attachment_info.h"
#include "rend/core/descriptor_set_binding.h"
#include "rend/core/draw_item.h"
#include "rend/core/rend_constants.h"
#include "rend/core/rend_object.h"
#include "rend/core/resource_usage.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace rend
{
    class CommandBuffer;
    class DescriptorSetLayout;
    class DrawPass;

    struct RenderPassInfo
    {
        DescriptorSetLayout* descriptor_set_layout{ nullptr };
        std::array<AttachmentInfo, constants::max_framebuffer_attachments> colour_attachment_info{};
        std::array<DescriptorSetBinding, constants::max_descriptor_set_bindings> descriptors{};
        std::array<ResourceUsageInfo, constants::max_explicit_resource_usages_per_pass> resource_usage_infos{};
        std::optional<AttachmentInfo> depth_attachment_info;
        uint32_t colour_attachment_info_count{ 0 };
        uint32_t descriptors_count{ 0 };
        uint32_t resource_usage_infos_count{ 0 };
    };

    struct DrawQueueItem
    {
        const DrawItem draw_item;
        const DrawPass* draw_pass;
    };

    // A single pass in the Render Graph.
    class RenderPass final : public RendObject
    {
    public:
        RenderPass(const std::string& name, const RenderPassInfo& info);
        ~RenderPass(void) = default;

        RenderPass(const RenderPass&) = delete;
        RenderPass(RenderPass&&) = delete;

        RenderPass& operator=(const RenderPass&) = delete;
        RenderPass& operator=(RenderPass&&) = delete;

        std::string_view get_name(void) const;
        std::span<const ResourceUsageInfo> get_resource_usage_infos(void) const;

        void add_draw_item(const DrawItem& draw_item, const DrawPass& draw_pass);
        void on_frame_begin(void);
        void execute(CommandBuffer& cmd) const;

    private:
        void _add_resource_usage(const std::string& name, ResourceAccess access, bool should_discard_content);
        PerPassData _construct_per_pass_data(void) const;
        void _transition_attachments(CommandBuffer& cmd) const;

    private:
        std::string m_name;
        DescriptorSet* m_descriptor_set{ nullptr };

        std::array<AttachmentInfo, constants::max_framebuffer_attachments> m_colour_attachment_infos{};
        std::array<ResourceUsageInfo, constants::max_resource_usages_per_pass> m_resource_usage_infos{};
        std::optional<AttachmentInfo> m_depth_attachment_info{};
        std::vector<DrawQueueItem> m_draw_items;

        uint32_t m_colour_attachment_infos_count{ 0 };
        uint32_t m_resource_usage_infos_count{ 0 };
    };
}

#endif
