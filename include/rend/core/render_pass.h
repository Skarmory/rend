#ifndef REND_CORE_RENDER_PASS_H
#define REND_CORE_RENDER_PASS_H

#pragma once

#include "rend_constants.h"
#include "rend_object.h"
#include "descriptor_set_binding.h"
#include "draw_item.h"

#include <array>
#include <cstdint>
#include <optional>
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
        std::array<AttachmentInfo, constants::max_framebuffer_attachments> colour_attachment_info{};
        std::optional<AttachmentInfo> depth_attachment_info;
        DescriptorSetLayout* descriptor_set_layout{ nullptr };
        std::array<DescriptorSetBinding, constants::max_descriptor_set_bindings> descriptors{};
        uint32_t colour_attachment_info_count{ 0 };
        uint32_t descriptors_count{ 0 };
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
        RenderPass(const std::string& name, RenderPassInfo info);
        ~RenderPass(void) = default;

        RenderPass(const RenderPass&) = delete;
        RenderPass(RenderPass&&) = delete;

        RenderPass& operator=(const RenderPass&) = delete;
        RenderPass& operator=(RenderPass&&) = delete;

        std::string_view get_name(void) const;

        void add_draw_item(const DrawItem& draw_item, const DrawPass& draw_pass);
        void on_frame_begin(void);
        void execute(CommandBuffer& cmd) const;

    private:
        PerPassData _construct_per_pass_data(void) const;
        void _transition_attachments(CommandBuffer& cmd) const;

    private:
        std::string m_name;
        RenderPassInfo m_info{};
        DescriptorSet* m_descriptor_set{ nullptr };
        std::vector<DrawQueueItem> m_draw_items;
    };
}

#endif
