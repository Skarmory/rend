#ifndef REND_VULKAN_HELPER_FUNCS_H
#define REND_VULKAN_HELPER_FUNCS_H

#include "rend/core/rend_defs.h"

#include <cstdint>
#include <span>
#include <vulkan/vulkan.h>

namespace rend
{

struct Attachment;

namespace vulkan_helpers
{

VkImageType             find_image_type(VkExtent3D extent);
VkImageViewType         find_image_view_type(VkImageType image_type, bool array, bool cube);
VkImageAspectFlags      find_image_aspects(VkFormat format);

//VkAttachmentDescription convert_attachment_description(const AttachmentInfo& info);
VkRenderingAttachmentInfo convert_colour_attachment(const Attachment& attachment);
VkRenderingAttachmentInfo convert_depthstencil_attachment(const Attachment& attachment);
void                    convert_colour_attachments(std::span<const Attachment> in_rend, std::span<VkRenderingAttachmentInfo> out_vk);
VkFormat                convert_format(Format format);
VkShaderStageFlagBits   convert_shader_stage(ShaderStage stage);
VkShaderStageFlags      convert_shader_stages(ShaderStages stages);
VkImageLayout           convert_image_layout(ImageLayout layout);
VkAttachmentLoadOp      convert_load_op(LoadOp op);
VkAttachmentStoreOp     convert_store_op(StoreOp op);
VkAccessFlagBits2        convert_memory_access(MemoryAccess access);
VkAccessFlags2           convert_memory_accesses(MemoryAccesses accesses);
VkPipelineBindPoint     convert_pipeline_bind_point(PipelineBindPoint bind_point);
VkPipelineStageFlagBits2 convert_pipeline_stage(PipelineStage stage);
VkPipelineStageFlags2    convert_pipeline_stages(PipelineStages stages);
VkPushConstantRange     convert_push_constant_range(PushConstantRange push_constant_range);
VkPrimitiveTopology     convert_topology(Topology topology);
VkPolygonMode           convert_polygon_mode(PolygonMode mode);
VkFrontFace             convert_front_face(FrontFace face);
VkCullModeFlagBits      convert_cull_mode(CullMode mode);
VkSampleCountFlagBits   convert_sample_count(MSAASamples samples);
VkCompareOp             convert_compare_op(CompareOp compare_op);
VkStencilOp             convert_stencil_op(StencilOp stencil_op);
VkLogicOp               convert_logic_op(LogicOp logic_op);
VkBlendFactor           convert_blend_factor(BlendFactor factor);
VkBlendOp               convert_blend_op(BlendOp op);
VkDynamicState          convert_dynamic_state(DynamicState state);
VkBufferUsageFlags      convert_buffer_usage_flags(BufferUsage usage);
VkImageUsageFlags       convert_image_usage_flags(ImageUsage usage);
VkDescriptorType        convert_descriptor_type(DescriptorType type);
VkImageCopy             convert_image_copy(const ImageImageCopyInfo& copy);
VkVertexInputAttributeDescription convert_vertex_attribute_info(const VertexAttributeInfo& info, uint32_t binding);
VkVertexInputBindingDescription convert_vertex_binding_info(const VertexBindingInfo& info);

ImageLayout             convert_image_layout(VkImageLayout layout);
uint32_t                convert_sample_count(VkSampleCountFlagBits samples);
Format                  convert_format(VkFormat format);
void                    convert_formats(std::span<const Format> in_rend, std::span<VkFormat> out_vk);

VkMemoryAllocateInfo                   gen_memory_allocate_info(void);
VkSamplerCreateInfo                    gen_sampler_create_info(void);
VkImageCreateInfo                      gen_image_create_info(void);
VkImageViewCreateInfo                  gen_image_view_create_info(void);
VkBufferCreateInfo                     gen_buffer_create_info(void);
VkShaderModuleCreateInfo               gen_shader_module_create_info(void);

VkPhysicalDeviceFeatures               gen_vk_1_0_features(void);
VkPhysicalDeviceVulkan11Features       gen_vk_1_1_features(void);
VkPhysicalDeviceVulkan12Features       gen_vk_1_2_features(void);

VkPipelineLayoutCreateInfo             gen_pipeline_layout_create_info(void);
VkPipelineShaderStageCreateInfo        gen_shader_stage_create_info(void);
VkPipelineVertexInputStateCreateInfo   gen_vertex_input_state_create_info(void);
VkPipelineInputAssemblyStateCreateInfo gen_input_assembly_state_create_info(void);
VkPipelineTessellationStateCreateInfo  gen_tessellation_state_create_info(void);
VkPipelineViewportStateCreateInfo      gen_viewport_state_create_info(void);
VkPipelineRasterizationStateCreateInfo gen_rasterisation_state_create_info(void);
VkPipelineMultisampleStateCreateInfo   gen_multisample_state_create_info(void);
VkPipelineDepthStencilStateCreateInfo  gen_depth_stencil_state_create_info(void);
VkPipelineColorBlendStateCreateInfo    gen_colour_blend_state_create_info(void);
VkPipelineDynamicStateCreateInfo       gen_dynamic_state_create_info(void);
VkGraphicsPipelineCreateInfo           gen_graphics_pipeline_create_info(const VkPipelineRenderingCreateInfo& rendering_create_info, VkPipelineLayout vk_pipeline_layout);
VkCommandPoolCreateInfo                gen_command_pool_create_info(void);
VkEventCreateInfo                      gen_event_create_info(void);
VkFenceCreateInfo                      gen_fence_create_info(void);
VkSemaphoreCreateInfo                  gen_semaphore_create_info(void);
VkDescriptorSetLayoutCreateInfo        gen_descriptor_set_layout_create_info(void);
VkDescriptorPoolCreateInfo             gen_descriptor_pool_create_info(void);
VkFramebufferCreateInfo                gen_framebuffer_create_info(void);
VkRenderPassCreateInfo                 gen_render_pass_create_info(void);
VkSwapchainCreateInfoKHR               gen_swapchain_create_info(void);

const char* stringify(VkImageLayout layout);
const char* stringify(VkSampleCountFlagBits sample_count);
const char* stringify(VkDescriptorType descriptor_type);

}

}

#endif
