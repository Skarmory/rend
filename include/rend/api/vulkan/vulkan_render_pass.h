//#ifndef REND_API_VULKAN_VULKAN_RENDER_PASS_H
//#define REND_API_VULKAN_VULKAN_RENDER_PASS_H
//
//#include "rend/core/render_pass.h"
//
//#include <string>
//#include <vulkan/vulkan.h>
//
//namespace rend
//{
//
//class VulkanRenderPass : public RenderPass 
//{
//    friend class VulkanRenderer;
//
//public:
//    VulkanRenderPass(const std::string& name, const RenderPassInfo& info, VkRenderPass vk_handle);
//    ~VulkanRenderPass(void) = default;
//
//    VkRenderPass vk_handle(void) const;
//
//    void begin(CommandBuffer& command_buffer, const PerPassData& per_pass_data) override;
//    void end(CommandBuffer& command_buffer) override;
//    void next_subpass(CommandBuffer& command_buffer) override;
//
//private:
//    VkRenderPass _vk_handle{ VK_NULL_HANDLE };
//};
//
//}
//
//#endif
//
