#include "rend/api/vulkan/vulkan_device_context.h"

#include "rend/core/descriptor_set_binding.h"
#include "rend/core/descriptor_set_layout.h"
#include "rend/core/descriptor_set_layout_binding.h"
#include "rend/core/descriptor_update_rate.h"
#include "rend/core/framebuffer.h"
#include "rend/core/gpu_buffer.h"
#include "rend/core/pipeline.h"
#include "rend/core/pipeline_layout.h"
#include "rend/core/rend.h"
#include "rend/core/rend_defs.h"
#include "rend/core/rend_constants.h"
#include "rend/core/render_pass.h"
#include "rend/core/shader_set.h"
#include "rend/core/texture_info.h"

#include "rend/core/logging/log_defs.h"
#include "rend/core/logging/log_manager.h"

#include "rend/api/vulkan/logical_device.h"
#include "rend/api/vulkan/physical_device.h"
#include "rend/api/vulkan/queue_family.h"
#include "rend/api/vulkan/vulkan_buffer.h"
#include "rend/api/vulkan/vulkan_command_buffer.h"
#include "rend/api/vulkan/vulkan_descriptor_set_layout.h"
#include "rend/api/vulkan/vulkan_helper_funcs.h"
#include "rend/api/vulkan/vulkan_instance.h"
#include "rend/api/vulkan/vulkan_pipeline_layout.h"
#include "rend/api/vulkan/vulkan_render_pass.h"
#include "rend/api/vulkan/vulkan_shader.h"
#include "rend/api/vulkan/vulkan_texture.h"

#include <array>
#include <cassert>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>

using namespace rend;

namespace
{
    void check_and_set_dynamic_state(DynamicStates have, DynamicState check, std::array<VkDynamicState, constants::max_dynamic_states>& store, int& next_idx)
    {
        if ((have & check) != DynamicState::NONE)
        {
            store[next_idx++] = vulkan_helpers::convert_dynamic_state(check);
        }
    }
}

namespace rend
{
    class Shader;
    enum class DeviceFeature : uint32_t;
}

VulkanDeviceContext::VulkanDeviceContext(VulkanInitInfo& vk_init_info, const Window& window)
{
    // Create Vulkan instance
    _vulkan_instance = new VulkanInstance(vk_init_info.extensions, vk_init_info.layers);

    auto& logger = core::logging::LogManager::get_instance();
    logger.add_log_channel("validation_channel");
    logger.bind_file_to_channel(core::logging::C_RENDERER_LOG_FILE_NAME, "validation_channel");
    logger.bind_file_to_channel("validation.log", "validation_channel");

    VkDebugUtilsMessengerCreateInfoEXT validation_messenger_create_info =
    {
        .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
        .pNext = nullptr,
        .flags = 0,
        .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT,
        .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT,
        .pfnUserCallback = _validation_message_callback,
        .pUserData = nullptr
    };

    _validation_messenger = _vulkan_instance->create_debug_utils_messenger(validation_messenger_create_info);

    // Create surface
    _vulkan_instance->create_surface(window);

    // Create physical devices
    std::vector<VkPhysicalDevice> physical_devices;
    _vulkan_instance->enumerate_physical_devices(physical_devices);

    for(size_t pd_idx = 0; pd_idx < physical_devices.size(); ++pd_idx)
    {
        _physical_devices.push_back(new PhysicalDevice(*_vulkan_instance, static_cast<uint32_t>(pd_idx), physical_devices[pd_idx]));
    }

    // Choose GPU
    _chosen_gpu = _find_physical_device(vk_init_info.features);
    if(_chosen_gpu == nullptr)
    {
        throw std::runtime_error("GPU with desired features not found");
    }

    // Create logical device
    _logical_device = _chosen_gpu->create_logical_device(vk_init_info.queues, vk_init_info.features);
    if(_logical_device == nullptr)
    {
        throw std::runtime_error("Failed to create device");
    }
}

VulkanDeviceContext::~VulkanDeviceContext(void)
{
    delete _logical_device;

    for(auto* physical_device : _physical_devices)
    {
        delete physical_device;
    }

    _vulkan_instance->destroy_debug_utils_messenger(_validation_messenger);

    delete _vulkan_instance;
}

PhysicalDevice* VulkanDeviceContext::gpu(void) const
{
    return _chosen_gpu;
}

LogicalDevice* VulkanDeviceContext::get_device(void) const
{
    return _logical_device;
}

const VulkanInstance& VulkanDeviceContext::vulkan_instance(void) const
{
    return *_vulkan_instance;
}

VulkanBufferInfo VulkanDeviceContext::create_buffer(const BufferInfo& info, VkMemoryPropertyFlags memory_properties)
{
    uint32_t queue_family_index = _logical_device->get_queue_family(QueueType::GRAPHICS)->get_index();

    // Create buffer
    VkBufferCreateInfo create_info    = vulkan_helpers::gen_buffer_create_info();
    create_info.size                  = info.element_count * info.element_size;
    create_info.usage                 = vulkan_helpers::convert_buffer_usage_flags(info.usage);
    create_info.sharingMode           = VK_SHARING_MODE_EXCLUSIVE;
    create_info.queueFamilyIndexCount = 1;
    create_info.pQueueFamilyIndices   = &queue_family_index;
    VkBuffer buffer = _logical_device->create_buffer(create_info);

    // Allocate memory and bind
    VkMemoryRequirements memory_reqs = _logical_device->get_buffer_memory_reqs(buffer);
    VkMemoryAllocateInfo alloc_info = vulkan_helpers::gen_memory_allocate_info();
    alloc_info.allocationSize = memory_reqs.size;
    alloc_info.memoryTypeIndex = _logical_device->find_memory_type(memory_reqs.memoryTypeBits, memory_properties);
    VkDeviceMemory memory = _logical_device->allocate_memory(alloc_info);
    _logical_device->bind_buffer_memory(buffer, memory);

    // Store related data in struct and return
    // TODO: Once multiple buffers can bind to the same memory hunk, expand the data stored here.
    //       We'll want a MemoryInfo and its size separate from the buffer info.
    VulkanBufferInfo buffer_info{};
    buffer_info.buffer = buffer;
    buffer_info.memory = memory;
    buffer_info.bytes = create_info.size; //memory_reqs.size;

    return buffer_info;
}

VulkanImageInfo VulkanDeviceContext::create_texture(const TextureInfo& info)
{
    // Create VkImage
    auto vk_extent = VkExtent3D{ .width = info.width, .height = info.height, .depth = info.depth };
    VkImageType vk_type = vulkan_helpers::find_image_type(vk_extent);
    VkFormat vk_format = vulkan_helpers::convert_format(info.format);
    VkImageUsageFlags vk_usage = vulkan_helpers::convert_image_usage_flags(info.usage);
    VkImageAspectFlags vk_aspect = vulkan_helpers::find_image_aspects(vk_format);

    uint32_t queue_family_index = _logical_device->get_queue_family(QueueType::GRAPHICS)->get_index();
    VkImageCreateInfo create_info = vulkan_helpers::gen_image_create_info();
    create_info.format = vk_format;
    create_info.imageType = vk_type;
    create_info.extent = vk_extent;
    create_info.mipLevels = info.mips;
    create_info.arrayLayers = info.layers;
    create_info.samples = vulkan_helpers::convert_sample_count(info.samples);
    create_info.tiling = VK_IMAGE_TILING_OPTIMAL;
    create_info.usage = vk_usage;
    create_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    create_info.queueFamilyIndexCount = 1;
    create_info.pQueueFamilyIndices = &queue_family_index;
    create_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    VkImage image = _logical_device->create_image(create_info);

    // Allocate memory and bind
    VkMemoryPropertyFlags mem_props = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    VkMemoryRequirements mem_reqs = _logical_device->get_image_memory_reqs(image);
    VkMemoryAllocateInfo alloc_info = vulkan_helpers::gen_memory_allocate_info();
    alloc_info.allocationSize = mem_reqs.size;
    alloc_info.memoryTypeIndex = _logical_device->find_memory_type(mem_reqs.memoryTypeBits, mem_props);

    auto* memory = _logical_device->allocate_memory(alloc_info);
    if (memory == VK_NULL_HANDLE)
    {
        _logical_device->destroy_image(image);
        return {};
    }
    _logical_device->bind_image_memory(image, memory);

    // Create view and sampler
    VkImageView view = _create_image_view(image, vk_format, VK_IMAGE_VIEW_TYPE_2D, vk_aspect, info.mips, info.layers);
    VkSampler sampler = _create_sampler();

    // Group related data in struct and return
    VulkanImageInfo image_info{};
    image_info.image   = image;
    image_info.memory  = memory;
    image_info.view    = view;
    image_info.sampler = sampler;

    return image_info;
}

VkShaderModule VulkanDeviceContext::create_shader(const void* code, const size_t bytes)
{
    VkShaderModuleCreateInfo info = vulkan_helpers::gen_shader_module_create_info();
    info.codeSize = bytes;
    info.pCode = static_cast<const uint32_t*>(code);

    VkShaderModule vk_module = _logical_device->create_shader_module(info);
    return vk_module;
}

VkFramebuffer VulkanDeviceContext::create_framebuffer(const FramebufferInfo& info)
{
    //VkImageView vk_image_views[rend::constants::max_framebuffer_attachments];
    size_t attachment_count = info.render_targets.size();

    std::array<VkFramebufferAttachmentImageInfo, rend::constants::max_framebuffer_attachments> vk_attachment_image_info{};
    std::array<VkFormat, rend::constants::max_framebuffer_attachments> formats{};

    for(size_t idx = 0; idx < attachment_count; ++idx)
    {
        //auto* vk_rt = static_cast<VulkanTexture*>(info.render_targets[idx]);
        //vk_image_views[idx] = vk_rt->vk_image_info().view;

        const auto& texture_info = info.render_targets[idx];

        formats[idx] = vulkan_helpers::convert_format(texture_info.format);

        vk_attachment_image_info[idx] =
        {
            .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_ATTACHMENT_IMAGE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .usage = vulkan_helpers::convert_image_usage_flags(texture_info.usage),
            .width = texture_info.width,
            .height = texture_info.height,
            .layerCount = texture_info.layers,
            .viewFormatCount = 1,
            .pViewFormats = &formats[idx]
        };
    }

    //if(info.depth_target)
    //{
    //    //auto* vk_dt = static_cast<VulkanTexture*>(info.depth_target);
    //    //vk_image_views[attachment_count] = vk_dt->vk_image_info().view;
    //    vk_attachment_image_info[attachment_count] =
    //    {
    //        .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_ATTACHMENT_IMAGE_INFO,
    //        .pNext = nullptr,
    //        .flags = 0,
    //        .usage = vulkan_helpers::convert_image_usage_flags(info.depth_target->usage),
    //        .width = info.depth_target->width,
    //        .height = info.depth_target->height,
    //        .layerCount = info.depth_target->layers,
    //        .viewFormatCount = 0,
    //        .pViewFormats = nullptr
    //    };

    //    ++attachment_count;
    //}

    VkFramebufferAttachmentsCreateInfo vk_framebuffer_attachments_create_info =
    {
        .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_ATTACHMENTS_CREATE_INFO,
        .pNext = nullptr,
        .attachmentImageInfoCount = static_cast<uint32_t>(attachment_count),
        .pAttachmentImageInfos = vk_attachment_image_info.data()
    };

    VkFramebufferCreateInfo create_info = vulkan_helpers::gen_framebuffer_create_info();
    create_info.pNext           = &vk_framebuffer_attachments_create_info;
    create_info.flags           = VK_FRAMEBUFFER_CREATE_IMAGELESS_BIT;
    create_info.renderPass      = static_cast<VulkanRenderPass*>(info.render_pass)->vk_handle();
    create_info.attachmentCount = static_cast<uint32_t>(attachment_count);
    //create_info.pAttachments    = vk_image_views;
    create_info.width           = info.width;
    create_info.height          = info.height;
    create_info.layers          = info.depth;

    VkFramebuffer vk_framebuffer = _logical_device->create_framebuffer(create_info);

    return vk_framebuffer;
}

VkRenderPass VulkanDeviceContext::create_render_pass(const RenderPassInfo& info)
{
    std::array<VkSubpassDescription, rend::constants::max_subpasses> vk_subpass_descs{};
    std::array<VkSubpassDependency, rend::constants::max_subpasses + 1> vk_subpass_deps{};
    std::array<VkAttachmentDescription, rend::constants::max_framebuffer_attachments> vk_attachment_descs{};

    std::array<VkAttachmentReference, rend::constants::max_subpasses * rend::constants::max_framebuffer_attachments> vk_attachment_refs{};
    std::array<uint32_t, rend::constants::max_subpasses * rend::constants::max_framebuffer_attachments> vk_preserve_refs{};
    size_t vk_attachment_ref_block_start{ 0 };
    size_t vk_preserve_ref_block_start{ 0 };

    for (size_t subpass_idx{ 0 }; subpass_idx < info.subpasses.size(); ++subpass_idx)
    {
        const SubPassDescription& rend_subpass = info.subpasses[subpass_idx];
        VkSubpassDescription& vk_subpass = vk_subpass_descs[subpass_idx];

        vk_subpass.flags = 0;
        vk_subpass.pipelineBindPoint = vulkan_helpers::convert_pipeline_bind_point(rend_subpass.bind_point);

        // Colour attachments
        if (!rend_subpass.colour_attachment_infos.empty())
        {
            size_t colour_attach_block_start = vk_attachment_ref_block_start;

            for (size_t attachment_idx{ 0 }; attachment_idx < rend_subpass.colour_attachment_infos.size(); ++attachment_idx)
            {
                VkAttachmentReference& ref = vk_attachment_refs[colour_attach_block_start + attachment_idx];
                ref.attachment = rend_subpass.colour_attachment_infos[attachment_idx];
                ref.layout     = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            }

            vk_subpass.colorAttachmentCount = static_cast<uint32_t>(rend_subpass.colour_attachment_infos.size());
            vk_subpass.pColorAttachments    = &vk_attachment_refs[colour_attach_block_start];
            vk_attachment_ref_block_start   = (colour_attach_block_start + rend_subpass.colour_attachment_infos.size());
        }

        // Input attachments
        if (!rend_subpass.input_attachment_infos.empty())
        {
            size_t input_attach_block_start = vk_attachment_ref_block_start;

            for(size_t attachment_idx{ 0 }; attachment_idx < rend_subpass.input_attachment_infos.size(); ++attachment_idx)
            {
                VkAttachmentReference& ref = vk_attachment_refs[input_attach_block_start + attachment_idx];
                ref.attachment = rend_subpass.input_attachment_infos[attachment_idx];
                ref.layout     = VK_IMAGE_LAYOUT_UNDEFINED;
            }

            vk_subpass.inputAttachmentCount = static_cast<uint32_t>(rend_subpass.input_attachment_infos.size());
            vk_subpass.pInputAttachments    = &vk_attachment_refs[input_attach_block_start];
            vk_attachment_ref_block_start   = (input_attach_block_start + rend_subpass.input_attachment_infos.size());
        }

        // Preserve
        if (!rend_subpass.preserve_attachments.empty())
        {
            size_t preserve_attach_block_start = vk_preserve_ref_block_start;

            for(size_t attachment_idx{ 0 }; attachment_idx < rend_subpass.preserve_attachments.size(); ++attachment_idx)
            {
                vk_preserve_refs[preserve_attach_block_start + attachment_idx] = rend_subpass.preserve_attachments[attachment_idx];
            }

            vk_subpass.preserveAttachmentCount = static_cast<uint32_t>(rend_subpass.preserve_attachments.size());
            vk_subpass.pPreserveAttachments    = &vk_preserve_refs[preserve_attach_block_start];
            vk_preserve_ref_block_start = (preserve_attach_block_start + rend_subpass.preserve_attachments.size());
        }

        // Resolve
        if (!rend_subpass.resolve_attachment_infos.empty())
        {
            size_t resolve_attach_block_start = vk_attachment_ref_block_start;

            for (size_t attachment_idx{ 0 }; attachment_idx < rend_subpass.resolve_attachment_infos.size(); ++attachment_idx)
            {
                VkAttachmentReference& ref = vk_attachment_refs[resolve_attach_block_start + attachment_idx];
                ref.attachment = rend_subpass.resolve_attachment_infos[attachment_idx];
                ref.layout     = VK_IMAGE_LAYOUT_UNDEFINED;
            }

            vk_subpass.pResolveAttachments = &vk_attachment_refs[resolve_attach_block_start];
            vk_attachment_ref_block_start  = (resolve_attach_block_start + rend_subpass.resolve_attachment_infos.size());
        }

        // Depth stencil
        if (rend_subpass.depth_stencil_attachment)
        {
            VkAttachmentReference& ref = vk_attachment_refs[vk_attachment_ref_block_start];
            ref.attachment = *rend_subpass.depth_stencil_attachment;
            ref.layout     = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

            vk_subpass.pDepthStencilAttachment = &vk_attachment_refs[vk_attachment_ref_block_start];
        }
    }

    // Set the subpass dependencies
    for(size_t subpass_dep_idx{ 0 }; subpass_dep_idx < info.subpass_dependencies.size(); ++subpass_dep_idx)
    {
        VkSubpassDependency& vk_subpass_dep = vk_subpass_deps[subpass_dep_idx];
        const SubPassDependency& rend_subpass_dep = info.subpass_dependencies[subpass_dep_idx];

        vk_subpass_dep.srcSubpass    = static_cast<uint32_t>(subpass_dep_idx == 0 ? VK_SUBPASS_EXTERNAL : subpass_dep_idx - 1);
        vk_subpass_dep.dstSubpass    = static_cast<uint32_t>(subpass_dep_idx);
        vk_subpass_dep.srcStageMask  = vulkan_helpers::convert_pipeline_stages(rend_subpass_dep.src_sync.stages);
        vk_subpass_dep.dstStageMask  = vulkan_helpers::convert_pipeline_stages(rend_subpass_dep.dst_sync.stages);
        vk_subpass_dep.srcAccessMask = vulkan_helpers::convert_memory_accesses(rend_subpass_dep.src_sync.accesses);
        vk_subpass_dep.dstAccessMask = vulkan_helpers::convert_memory_accesses(rend_subpass_dep.dst_sync.accesses);
        vk_subpass_dep.dependencyFlags = 0;
    }

    // Set the external passes properly
    VkSubpassDependency& final_dep = vk_subpass_deps[info.subpass_dependencies.size() - 1];
    vk_subpass_deps[info.subpass_dependencies.size()] =
    {
        .srcSubpass = static_cast<uint32_t>(info.subpass_dependencies.size() - 1),
        .dstSubpass = VK_SUBPASS_EXTERNAL,
        .srcStageMask = final_dep.dstStageMask,
        .dstStageMask = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
        .srcAccessMask = final_dep.dstAccessMask,
        .dstAccessMask = VK_ACCESS_MEMORY_READ_BIT,
        .dependencyFlags =  static_cast<VkDependencyFlags>(0)
    };

    // Set the attachment descriptions
    {
        for(size_t attachment_idx{ 0 }; attachment_idx < info.attachment_infos.size(); ++attachment_idx)
        {
            vk_attachment_descs[attachment_idx] = vulkan_helpers::convert_attachment_description(info.attachment_infos[attachment_idx]);
        }
    }

    VkRenderPassCreateInfo create_info = vulkan_helpers::gen_render_pass_create_info();
    create_info.attachmentCount = static_cast<uint32_t>(info.attachment_infos.size());
    create_info.pAttachments    = vk_attachment_descs.data();
    create_info.subpassCount    = static_cast<uint32_t>(info.subpasses.size());
    create_info.pSubpasses      = vk_subpass_descs.data();
    create_info.dependencyCount = static_cast<uint32_t>((info.subpass_dependencies.size() + 1));
    create_info.pDependencies   = vk_subpass_deps.data();

    VkRenderPass vk_render_pass = _logical_device->create_render_pass(create_info);
    return vk_render_pass;

    //if(vk_render_pass == VK_NULL_HANDLE)
    //{
    //    return NULL_HANDLE;
    //}
    //RenderPassHandle handle = _vk_render_passes.allocate(vk_render_pass);
    //return handle;
}

VkPipelineLayout VulkanDeviceContext::create_pipeline_layout(const PipelineLayoutInfo& info)
{
    std::array<VkDescriptorSetLayout, static_cast<int>(DescriptorUpdateRate::Count)> vk_descriptor_set_layouts{};
    //vk_descriptor_set_layouts.reserve(info.descriptor_set_layouts.size());

    assert(info.descriptor_set_layouts.size() == vk_descriptor_set_layouts.size());

    uint32_t descriptor_set_count = 0;
    for(int idx = 0; idx < static_cast<int>(DescriptorUpdateRate::Count); ++idx)
    {
        if (info.descriptor_set_layouts[idx] == nullptr)
        {
            continue;
        }

        vk_descriptor_set_layouts[descriptor_set_count] = static_cast<VulkanDescriptorSetLayout*>(info.descriptor_set_layouts[idx])->vk_handle();
        ++descriptor_set_count;
    }

    std::vector<VkPushConstantRange> vk_push_constant_ranges;
    vk_push_constant_ranges.reserve(info.push_constant_ranges.size());

    for(const auto& pcr : info.push_constant_ranges)
    {
        vk_push_constant_ranges.push_back(vulkan_helpers::convert_push_constant_range(pcr));
    }

    VkPipelineLayoutCreateInfo pipeline_layout_create_info = vulkan_helpers::gen_pipeline_layout_create_info();
    pipeline_layout_create_info.setLayoutCount             = descriptor_set_count;
    pipeline_layout_create_info.pSetLayouts                = vk_descriptor_set_layouts.data();
    pipeline_layout_create_info.pushConstantRangeCount     = static_cast<uint32_t>(vk_push_constant_ranges.size());
    pipeline_layout_create_info.pPushConstantRanges        = vk_push_constant_ranges.data();

    VkPipelineLayout pipeline_layout = _logical_device->create_pipeline_layout(pipeline_layout_create_info);
    return pipeline_layout;
}

VkPipeline VulkanDeviceContext::create_pipeline(const PipelineInfo& info)
{
    VkGraphicsPipelineCreateInfo pipeline_create_info = vulkan_helpers::gen_graphics_pipeline_create_info();
    pipeline_create_info.layout             = static_cast<const VulkanPipelineLayout&>(info.shader_set->get_pipeline_layout()).vk_handle();
    pipeline_create_info.renderPass         = static_cast<VulkanRenderPass*>(info.render_pass)->vk_handle();
    pipeline_create_info.subpass            = info.subpass;
    pipeline_create_info.basePipelineHandle = VK_NULL_HANDLE;
    pipeline_create_info.basePipelineIndex  = 0;

    // Shader stages
    std::array<VkPipelineShaderStageCreateInfo, SHADER_STAGE_COUNT> shader_create_infos{};
    int create_info_idx{ 0 };

    const Shader* vertex_shader = info.shader_set->get_shader(ShaderIndex::SHADER_INDEX_VERTEX);
    if(vertex_shader != nullptr)
    {
        shader_create_infos[create_info_idx]        = vulkan_helpers::gen_shader_stage_create_info();
        shader_create_infos[create_info_idx].module = static_cast<const VulkanShader*>(vertex_shader)->vk_handle();
        shader_create_infos[create_info_idx].pName  = "main";
        shader_create_infos[create_info_idx].pSpecializationInfo = nullptr;
        shader_create_infos[create_info_idx].stage  = VK_SHADER_STAGE_VERTEX_BIT;
        ++create_info_idx;
    }

    const Shader* fragment_shader = info.shader_set->get_shader(ShaderIndex::SHADER_INDEX_FRAGMENT);
    if(fragment_shader != nullptr)
    {
        shader_create_infos[create_info_idx] = vulkan_helpers::gen_shader_stage_create_info();
        shader_create_infos[create_info_idx].module = static_cast<const VulkanShader*>(fragment_shader)->vk_handle();
        shader_create_infos[create_info_idx].pName = "main";
        shader_create_infos[create_info_idx].pSpecializationInfo = nullptr;
        shader_create_infos[create_info_idx].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        ++create_info_idx;
    }

    pipeline_create_info.stageCount = create_info_idx;
    pipeline_create_info.pStages    = shader_create_infos.data();

    // Color blend attachments
    create_info_idx = 0;
    std::array<VkPipelineColorBlendAttachmentState, constants::max_framebuffer_attachments> vk_colour_blend_attachments{};
    for(size_t colour_blend_idx{ 0 }; colour_blend_idx < info.colour_blending_info.blend_attachments_count; ++colour_blend_idx)
    {
        const ColourBlendAttachment* attachment = &info.colour_blending_info.blend_attachments[colour_blend_idx];
        vk_colour_blend_attachments[colour_blend_idx].blendEnable         = static_cast<VkBool32>(attachment->blend_enabled);
        vk_colour_blend_attachments[colour_blend_idx].srcColorBlendFactor = vulkan_helpers::convert_blend_factor(attachment->colour_src_factor);
        vk_colour_blend_attachments[colour_blend_idx].dstColorBlendFactor = vulkan_helpers::convert_blend_factor(attachment->colour_dst_factor);
        vk_colour_blend_attachments[colour_blend_idx].colorBlendOp        = vulkan_helpers::convert_blend_op(attachment->colour_blend_op);
        vk_colour_blend_attachments[colour_blend_idx].srcAlphaBlendFactor = vulkan_helpers::convert_blend_factor(attachment->alpha_src_factor);
        vk_colour_blend_attachments[colour_blend_idx].dstAlphaBlendFactor = vulkan_helpers::convert_blend_factor(attachment->alpha_dst_factor);
        vk_colour_blend_attachments[colour_blend_idx].alphaBlendOp        = vulkan_helpers::convert_blend_op(attachment->alpha_blend_op);
        vk_colour_blend_attachments[colour_blend_idx].colorWriteMask      = static_cast<VkColorComponentFlags>(attachment->colour_write_mask);
        ++create_info_idx;
    }

    VkPipelineColorBlendStateCreateInfo colour_blend_state_create_info = vulkan_helpers::gen_colour_blend_state_create_info();
    colour_blend_state_create_info.logicOpEnable     = static_cast<VkBool32>(info.colour_blending_info.logic_op_enabled);
    colour_blend_state_create_info.logicOp           = vulkan_helpers::convert_logic_op(info.colour_blending_info.logic_op);
    colour_blend_state_create_info.attachmentCount   = create_info_idx;
    colour_blend_state_create_info.pAttachments      = vk_colour_blend_attachments.data();
    colour_blend_state_create_info.blendConstants[0] = info.colour_blending_info.blend_constants[0];
    colour_blend_state_create_info.blendConstants[1] = info.colour_blending_info.blend_constants[1];
    colour_blend_state_create_info.blendConstants[2] = info.colour_blending_info.blend_constants[2];
    colour_blend_state_create_info.blendConstants[3] = info.colour_blending_info.blend_constants[3];

    pipeline_create_info.pColorBlendState = &colour_blend_state_create_info;

    // Dynamic states 
    create_info_idx = 0;
    std::array<VkDynamicState, constants::max_dynamic_states> vk_dynamic_states{};
    ::check_and_set_dynamic_state(info.dynamic_states, DynamicState::VIEWPORT, vk_dynamic_states, create_info_idx);
    ::check_and_set_dynamic_state(info.dynamic_states, DynamicState::SCISSOR, vk_dynamic_states, create_info_idx);
    ::check_and_set_dynamic_state(info.dynamic_states, DynamicState::LINE_WIDTH, vk_dynamic_states, create_info_idx);
    ::check_and_set_dynamic_state(info.dynamic_states, DynamicState::DEPTH_BIAS, vk_dynamic_states, create_info_idx);
    ::check_and_set_dynamic_state(info.dynamic_states, DynamicState::BLEND_CONSTANTS, vk_dynamic_states, create_info_idx);
    ::check_and_set_dynamic_state(info.dynamic_states, DynamicState::DEPTH_BOUNDS, vk_dynamic_states, create_info_idx);
    ::check_and_set_dynamic_state(info.dynamic_states, DynamicState::STENCIL_COMPARE_MASK, vk_dynamic_states, create_info_idx);
    ::check_and_set_dynamic_state(info.dynamic_states, DynamicState::STENCIL_WRITE_MASK, vk_dynamic_states, create_info_idx);
    ::check_and_set_dynamic_state(info.dynamic_states, DynamicState::STENCIL_REFERENCE, vk_dynamic_states, create_info_idx);

    VkPipelineDynamicStateCreateInfo dynamic_state_create_info = vulkan_helpers::gen_dynamic_state_create_info();
    dynamic_state_create_info.dynamicStateCount = create_info_idx;
    dynamic_state_create_info.pDynamicStates    = vk_dynamic_states.data();

    pipeline_create_info.pDynamicState = &dynamic_state_create_info;

    // Vertex input info
    create_info_idx = 0;
    std::array<VkVertexInputBindingDescription, 4> vk_input_binding_descs{}; // TODO: Figure out max input bindings
    std::array<VkVertexInputAttributeDescription, constants::max_vertex_attributes> vk_attribute_descs{};

    const auto& vertex_binding_info = info.shader_set->get_vertex_bindings();
    for(size_t vb_idx = 0; vb_idx < vertex_binding_info.size(); ++vb_idx)
    {
        vk_input_binding_descs[vb_idx] = vulkan_helpers::convert_vertex_binding_info(vertex_binding_info[vb_idx]);

        for(size_t va_idx = 0; va_idx < vertex_binding_info[vb_idx].attributes.size(); ++va_idx)
        {
            vk_attribute_descs[create_info_idx] = vulkan_helpers::convert_vertex_attribute_info(vertex_binding_info[vb_idx].attributes[va_idx], vk_input_binding_descs[vb_idx].binding);
            ++create_info_idx;
        }
    }

    VkPipelineVertexInputStateCreateInfo vertex_input_state_create_info = vulkan_helpers::gen_vertex_input_state_create_info();
    vertex_input_state_create_info.vertexBindingDescriptionCount   = static_cast<uint32_t>(vertex_binding_info.size());
    vertex_input_state_create_info.pVertexBindingDescriptions      = vk_input_binding_descs.data();
    vertex_input_state_create_info.vertexAttributeDescriptionCount = create_info_idx;
    vertex_input_state_create_info.pVertexAttributeDescriptions    = vk_attribute_descs.data();

    pipeline_create_info.pVertexInputState = &vertex_input_state_create_info;

    // Input assembly info
    VkPipelineInputAssemblyStateCreateInfo input_assembly_create_info = vulkan_helpers::gen_input_assembly_state_create_info();
    input_assembly_create_info.topology               = vulkan_helpers::convert_topology(info.topology);
    input_assembly_create_info.primitiveRestartEnable = static_cast<VkBool32>(info.primitive_restart);

    pipeline_create_info.pInputAssemblyState = &input_assembly_create_info;

    // Tessellation info
    VkPipelineTessellationStateCreateInfo tessellation_state_create_info = vulkan_helpers::gen_tessellation_state_create_info();
    tessellation_state_create_info.patchControlPoints = info.patch_control_points;

    pipeline_create_info.pTessellationState = &tessellation_state_create_info;

    // Viewport info
    std::array<VkViewport, rend::constants::max_viewports> vk_viewports{};
    std::array<VkRect2D, rend::constants::max_scissors> vk_scissors{};

    if((info.dynamic_states & DynamicState::VIEWPORT) == DynamicState::NONE)
    {
        for(size_t i{ 0 }; i < info.viewport_info_count; ++i)
        {
            vk_viewports[i].x         = info.viewport_info[i].x;
            vk_viewports[i].y         = info.viewport_info[i].y;
            vk_viewports[i].width     = info.viewport_info[i].width;
            vk_viewports[i].height    = info.viewport_info[i].height;
            vk_viewports[i].minDepth = info.viewport_info[i].min_depth;
            vk_viewports[i].maxDepth = info.viewport_info[i].max_depth;
        }
    }

    if((info.dynamic_states & DynamicState::SCISSOR) == DynamicState::NONE)
    {
        for(size_t i{ 0 }; i < info.scissor_info_count; ++i)
        {
            vk_scissors[i].offset.x         = static_cast<int32_t>(info.scissor_info[i].x);
            vk_scissors[i].offset.y         = static_cast<int32_t>(info.scissor_info[i].y);
            vk_scissors[i].extent.width     = static_cast<uint32_t>(info.scissor_info[i].width);
            vk_scissors[i].extent.height    = static_cast<uint32_t>(info.scissor_info[i].height);
        }
    }

    VkPipelineViewportStateCreateInfo viewport_state_create_info = vulkan_helpers::gen_viewport_state_create_info();
    viewport_state_create_info.viewportCount = info.viewport_info_count;
    viewport_state_create_info.pViewports    = vk_viewports.data();
    viewport_state_create_info.scissorCount  = info.scissor_info_count;
    viewport_state_create_info.pScissors     = vk_scissors.data();

    pipeline_create_info.pViewportState = &viewport_state_create_info;

    // Rasterisation info
    VkPipelineRasterizationStateCreateInfo rasterisation_state_create_info = vulkan_helpers::gen_rasterisation_state_create_info();
    rasterisation_state_create_info.depthClampEnable        = static_cast<VkBool32>(info.rasteriser_info.depth_clamp_enabled);
    rasterisation_state_create_info.rasterizerDiscardEnable = static_cast<VkBool32>(info.rasteriser_info.discard_enabled);
    rasterisation_state_create_info.polygonMode             = vulkan_helpers::convert_polygon_mode(info.rasteriser_info.polygon_mode);
    rasterisation_state_create_info.cullMode                = vulkan_helpers::convert_cull_mode(info.rasteriser_info.cull_mode);
    rasterisation_state_create_info.frontFace               = vulkan_helpers::convert_front_face(info.rasteriser_info.front_face);
    rasterisation_state_create_info.depthBiasEnable         = static_cast<VkBool32>(info.rasteriser_info.depth_bias_enabled);
    rasterisation_state_create_info.depthBiasConstantFactor = info.rasteriser_info.depth_bias_constant_factor;
    rasterisation_state_create_info.depthBiasClamp          = info.rasteriser_info.depth_bias_clamp;
    rasterisation_state_create_info.depthBiasSlopeFactor    = info.rasteriser_info.depth_bias_slope_factor;
    rasterisation_state_create_info.lineWidth               = info.rasteriser_info.line_width;

    pipeline_create_info.pRasterizationState = &rasterisation_state_create_info;

    // Multisampling info
    VkPipelineMultisampleStateCreateInfo multisample_state_create_info = vulkan_helpers::gen_multisample_state_create_info();
    multisample_state_create_info.rasterizationSamples  = vulkan_helpers::convert_sample_count(info.multisampling_info.sample_count);
    multisample_state_create_info.sampleShadingEnable   = static_cast<VkBool32>(info.multisampling_info.sample_shading_enabled);
    multisample_state_create_info.minSampleShading      = info.multisampling_info.min_sample_shading;
    multisample_state_create_info.pSampleMask           = &info.multisampling_info.sample_mask;
    multisample_state_create_info.alphaToCoverageEnable = static_cast<VkBool32>(info.multisampling_info.alpha_to_coverage_enabled);
    multisample_state_create_info.alphaToOneEnable      = static_cast<VkBool32>(info.multisampling_info.alpha_to_one_enabled);

    pipeline_create_info.pMultisampleState = &multisample_state_create_info;

    // Depth stencil info
    VkPipelineDepthStencilStateCreateInfo depth_stencil_create_info = vulkan_helpers::gen_depth_stencil_state_create_info();
    depth_stencil_create_info.depthTestEnable       = static_cast<VkBool32>(info.depth_stencil_info.depth_test_enabled);
    depth_stencil_create_info.depthWriteEnable      = static_cast<VkBool32>(info.depth_stencil_info.depth_write_enabled);
    depth_stencil_create_info.depthCompareOp        = vulkan_helpers::convert_compare_op(info.depth_stencil_info.compare_op);
    depth_stencil_create_info.depthBoundsTestEnable = static_cast<VkBool32>(info.depth_stencil_info.depth_bounds_test_enabled);
    depth_stencil_create_info.stencilTestEnable     = static_cast<VkBool32>(info.depth_stencil_info.stencil_test_enabled);
    depth_stencil_create_info.front.failOp          = vulkan_helpers::convert_stencil_op(info.depth_stencil_info.front_stencil_fail_op);
    depth_stencil_create_info.front.passOp          = vulkan_helpers::convert_stencil_op(info.depth_stencil_info.front_stencil_success_op);
    depth_stencil_create_info.front.depthFailOp     = vulkan_helpers::convert_stencil_op(info.depth_stencil_info.front_stencil_depth_fail_op);
    depth_stencil_create_info.front.compareOp       = vulkan_helpers::convert_compare_op(info.depth_stencil_info.front_stencil_compare_op);
    depth_stencil_create_info.front.compareMask     = info.depth_stencil_info.front_stencil_compare_mask;
    depth_stencil_create_info.front.writeMask       = info.depth_stencil_info.front_stencil_write_mask;
    depth_stencil_create_info.front.reference       = info.depth_stencil_info.front_stencil_reference;
    depth_stencil_create_info.back.failOp           = vulkan_helpers::convert_stencil_op(info.depth_stencil_info.back_stencil_fail_op);
    depth_stencil_create_info.back.passOp           = vulkan_helpers::convert_stencil_op(info.depth_stencil_info.back_stencil_success_op);
    depth_stencil_create_info.back.depthFailOp      = vulkan_helpers::convert_stencil_op(info.depth_stencil_info.back_stencil_depth_fail_op);
    depth_stencil_create_info.back.compareOp        = vulkan_helpers::convert_compare_op(info.depth_stencil_info.back_stencil_compare_op);
    depth_stencil_create_info.back.compareMask      = info.depth_stencil_info.back_stencil_compare_mask;
    depth_stencil_create_info.back.writeMask        = info.depth_stencil_info.back_stencil_write_mask;
    depth_stencil_create_info.back.reference        = info.depth_stencil_info.back_stencil_reference;
    depth_stencil_create_info.minDepthBounds        = info.depth_stencil_info.min_depth_bound;
    depth_stencil_create_info.maxDepthBounds        = info.depth_stencil_info.max_depth_bound;

    pipeline_create_info.pDepthStencilState           = &depth_stencil_create_info;

    VkPipeline pipeline = _logical_device->create_pipeline(pipeline_create_info);
    return pipeline;
}

VkDescriptorPool VulkanDeviceContext::create_descriptor_pool(const DescriptorPoolInfo& info)
{
    std::array<VkDescriptorPoolSize, static_cast<uint32_t>(DescriptorType::COUNT)> vk_pool_sizes{};

    for(size_t idx{ 0 }; idx < info.pool_sizes_count; ++idx)
    {
        vk_pool_sizes[idx].type            = vulkan_helpers::convert_descriptor_type(info.pool_sizes[idx].type);
        vk_pool_sizes[idx].descriptorCount = info.pool_sizes[idx].count;
    }

    VkDescriptorPoolCreateInfo vk_info = vulkan_helpers::gen_descriptor_pool_create_info();
    vk_info.flags                      = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    vk_info.maxSets                    = info.max_sets;
    vk_info.pPoolSizes                 = vk_pool_sizes.data();
    vk_info.poolSizeCount              = info.pool_sizes_count;

   VkDescriptorPool vk_pool = _logical_device->create_descriptor_pool(vk_info); 
   return vk_pool;
}

VulkanDescriptorSetInfo VulkanDeviceContext::create_descriptor_set(VkDescriptorPool pool, VkDescriptorSetLayout layout)
{
    std::vector<VkDescriptorSetLayout> layouts = { layout };
    VkDescriptorSet vk_set = _logical_device->allocate_descriptor_sets(layouts, pool)[0];

    VulkanDescriptorSetInfo descriptor_set{};
    descriptor_set.set = vk_set;
    descriptor_set.pool = pool;
    descriptor_set.layout = layout;

    return descriptor_set;
}

VkDescriptorSetLayout VulkanDeviceContext::create_descriptor_set_layout(const DescriptorSetLayoutInfo& info)
{
    std::vector<VkDescriptorSetLayoutBinding> vk_descriptor_set_layout_bindings;

    for(size_t idx{0}; idx < info.layout_bindings.size(); ++idx)
    {
        VkDescriptorSetLayoutBinding vk_descriptor_set_layout_binding{};
        vk_descriptor_set_layout_binding.binding            = info.layout_bindings[idx].binding;
        vk_descriptor_set_layout_binding.descriptorType     = vulkan_helpers::convert_descriptor_type(info.layout_bindings[idx].descriptor_type);
        vk_descriptor_set_layout_binding.descriptorCount    = info.layout_bindings[idx].descriptor_count;
        vk_descriptor_set_layout_binding.stageFlags         = info.layout_bindings[idx].shader_stages;
        vk_descriptor_set_layout_binding.pImmutableSamplers = nullptr;

        vk_descriptor_set_layout_bindings.push_back(vk_descriptor_set_layout_binding);
    }

    VkDescriptorSetLayoutCreateInfo create_info = vulkan_helpers::gen_descriptor_set_layout_create_info();
    create_info.pBindings    = vk_descriptor_set_layout_bindings.data();
    create_info.bindingCount = static_cast<uint32_t>(vk_descriptor_set_layout_bindings.size());

    VkDescriptorSetLayout vk_descriptor_set_layout = _logical_device->create_descriptor_set_layout(create_info);
    return vk_descriptor_set_layout;
}

VkCommandBuffer VulkanDeviceContext::create_command_buffer(VkCommandPool command_pool)
{
    auto vk_command_buffers = _logical_device->allocate_command_buffers(1, VK_COMMAND_BUFFER_LEVEL_PRIMARY, command_pool);
    return vk_command_buffers[0];
}

void VulkanDeviceContext::destroy_command_buffer(VkCommandBuffer buffer, VkCommandPool pool)
{
    std::vector<VkCommandBuffer> vk_command_buffers{ buffer };
    _logical_device->free_command_buffers(vk_command_buffers, pool);
}

void VulkanDeviceContext::destroy_descriptor_pool(VkDescriptorPool pool)
{
    _logical_device->destroy_descriptor_pool(pool);
}

//TODO: Update to handle multiple
void VulkanDeviceContext::destroy_descriptor_set(const VulkanDescriptorSetInfo& set_info)
{
    _logical_device->free_descriptor_sets(&set_info.set, 1, set_info.pool);
}

void VulkanDeviceContext::destroy_descriptor_set_layout(VkDescriptorSetLayout descriptor_set_layout)
{
    _logical_device->destroy_descriptor_set_layout(descriptor_set_layout);
}

VulkanImageInfo VulkanDeviceContext::register_swapchain_image(VkImage swapchain_image, VkFormat format)
{
    VkImageView view = _create_image_view(swapchain_image, format, VK_IMAGE_VIEW_TYPE_2D, VK_IMAGE_ASPECT_COLOR_BIT, 1, 1);

    VulkanImageInfo image_info{};
    image_info.image = swapchain_image;
    image_info.view = view;
    image_info.is_swapchain = true;

    return image_info;
}

void VulkanDeviceContext::destroy_buffer(const VulkanBufferInfo& buffer_info)
{
    _logical_device->destroy_buffer(buffer_info.buffer);
    _logical_device->free_memory(buffer_info.memory);
}

void VulkanDeviceContext::destroy_texture(const VulkanImageInfo& image_info)
{
    if(image_info.is_swapchain)
    {
        // Only swapchain can destroy the swapchain images
        return;
    }

    if(image_info.sampler != VK_NULL_HANDLE)
    {
        _logical_device->destroy_sampler(image_info.sampler);
    }

    _logical_device->destroy_image_view(image_info.view);
    _logical_device->destroy_image(image_info.image);
    _logical_device->free_memory(image_info.memory);
}

void VulkanDeviceContext::destroy_shader(VkShaderModule shader)
{
    _logical_device->destroy_shader_module(shader);
}

void VulkanDeviceContext::destroy_framebuffer(VkFramebuffer framebuffer)
{
    _logical_device->destroy_framebuffer(framebuffer);
}

void VulkanDeviceContext::destroy_render_pass(VkRenderPass render_pass)
{
    _logical_device->destroy_render_pass(render_pass);
}

void VulkanDeviceContext::destroy_pipeline_layout(VkPipelineLayout pipeline_layout)
{
    _logical_device->destroy_pipeline_layout(pipeline_layout);
}

void VulkanDeviceContext::destroy_pipeline(VkPipeline pipeline)
{
    _logical_device->destroy_pipeline(pipeline);
}

void VulkanDeviceContext::unregister_swapchain_image(const VulkanImageInfo& image_info)
{
    _logical_device->destroy_image_view(image_info.view);
}

VkEvent VulkanDeviceContext::create_event(const VkEventCreateInfo& info)
{
    return _logical_device->create_event(info);
}

VkFence VulkanDeviceContext::create_fence(const VkFenceCreateInfo& info)
{
    return _logical_device->create_fence(info);
}

VkSemaphore VulkanDeviceContext::create_semaphore(const VkSemaphoreCreateInfo& info)
{
    return _logical_device->create_semaphore(info);
}

VkCommandPool VulkanDeviceContext::create_command_pool(void)
{
    VkCommandPoolCreateInfo create_info = vulkan_helpers::gen_command_pool_create_info();
    create_info.flags                   = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    create_info.queueFamilyIndex        = _logical_device->get_queue_family(QueueType::GRAPHICS)->get_index();

    VkCommandPool vk_command_pool = _logical_device->create_command_pool(create_info);
    return vk_command_pool;
}

void VulkanDeviceContext::destroy_event(VkEvent event)
{
    _logical_device->destroy_event(event);
}

void VulkanDeviceContext::destroy_fence(VkFence fence)
{
    _logical_device->destroy_fence(fence);
}

void VulkanDeviceContext::destroy_semaphore(VkSemaphore semaphore)
{
    _logical_device->destroy_semaphore(semaphore);
}

void VulkanDeviceContext::destroy_command_pool(VkCommandPool command_pool)
{
    _logical_device->destroy_command_pool(command_pool);
}

void VulkanDeviceContext::write_descriptor_bindings(VkDescriptorSet descriptor_set, const std::vector<DescriptorSetBinding>& bindings)
{
    // TODO: figure out good values
    const int C_DESC_BUFFERS_MAX = 8;
    const int C_DESC_IMAGES_MAX = 8;

    std::vector<VkWriteDescriptorSet> vk_write_sets;
    std::array<VkDescriptorBufferInfo, C_DESC_BUFFERS_MAX> vk_desc_buffer_infos{};
    std::array<VkDescriptorImageInfo, C_DESC_IMAGES_MAX> vk_desc_image_infos{};

    size_t desc_buffer_idx = 0;
    size_t desc_image_idx = 0;
    for(const auto& binding : bindings)
    {
        VkWriteDescriptorSet write_desc = {};
        write_desc.sType            = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write_desc.pNext            = nullptr;
        write_desc.dstSet           = descriptor_set;
        write_desc.dstBinding       = binding.slot;
        write_desc.dstArrayElement  = 0;
        write_desc.descriptorCount  = 1;
        write_desc.descriptorType   = vulkan_helpers::convert_descriptor_type(binding.type);

        switch(binding.type)
        {
            case DescriptorType::COMBINED_IMAGE_SAMPLER:
            case DescriptorType::SAMPLED_IMAGE:
            {
                //VulkanImageInfo& image_info = *_vk_image_infos.get(binding.handle);

                const auto& image_info = static_cast<VulkanTexture*>(binding.resource)->vk_image_info();

                VkDescriptorImageInfo vk_descriptor_image_info{};
                //vk_descriptor_image_info.sampler = *_vk_samplers.get(image_info.sampler_handle);
                //vk_descriptor_image_info.imageView = *_vk_image_views.get(image_info.view_handle);
                vk_descriptor_image_info.sampler = image_info.sampler;
                vk_descriptor_image_info.imageView = image_info.view;
                vk_descriptor_image_info.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

                vk_desc_image_infos[desc_image_idx] = vk_descriptor_image_info;

                write_desc.pImageInfo = &vk_desc_image_infos[desc_image_idx];
                ++desc_image_idx;

                break;
            }

            case DescriptorType::UNIFORM_BUFFER:
            {
                //VulkanBufferInfo& buffer_info = *_vk_buffer_infos.get(binding.handle);

                const auto& buffer_info = static_cast<VulkanBuffer*>(binding.resource)->vk_buffer_info();

                VkDescriptorBufferInfo vk_buffer_info{};
                vk_buffer_info.buffer  = buffer_info.buffer;
                vk_buffer_info.offset = 0;
                vk_buffer_info.range   = buffer_info.bytes;

                vk_desc_buffer_infos[desc_buffer_idx] = vk_buffer_info;

                write_desc.pBufferInfo = &vk_desc_buffer_infos[desc_buffer_idx];
                ++desc_buffer_idx;

                break;
            }

            default:
                throw std::runtime_error("Binding type not yet implemented.");
                break;
        }

        vk_write_sets.push_back(write_desc);
    }

    _logical_device->update_descriptor_sets( vk_write_sets );
}

void* VulkanDeviceContext::map_buffer_memory(GPUBuffer& buffer, size_t bytes)
{
    void* mapped = nullptr;
    const auto& buffer_info = static_cast<VulkanBuffer&>(buffer).vk_buffer_info();
    _logical_device->map_memory(buffer_info.memory, bytes, 0, &mapped);
    return mapped;
}

void VulkanDeviceContext::unmap_buffer_memory(GPUBuffer& buffer)
{
    const auto& buffer_info = static_cast<VulkanBuffer&>(buffer).vk_buffer_info();
    _logical_device->unmap_memory(buffer_info.memory);
}

void* VulkanDeviceContext::map_image_memory(GPUTexture& texture, size_t bytes)
{
    void* mapped = nullptr;
    const auto& image_info = static_cast<VulkanTexture&>(texture).vk_image_info();
    _logical_device->map_memory(image_info.memory, bytes, 0, &mapped);
    return mapped;
}

void VulkanDeviceContext::unmap_image_memory(GPUTexture& texture)
{
    const auto& image_info = static_cast<VulkanTexture&>(texture).vk_image_info();
    _logical_device->unmap_memory(image_info.memory);
}

void VulkanDeviceContext::queue_submit(const VulkanCommandBuffer& cmd, QueueType queue, const std::vector<Semaphore*>& wait_for_semaphores, const std::vector<Semaphore*>& signal_semaphores, const Fence* signal_fence)
{
    VkCommandBuffer vk_command_buffer = cmd.vk_handle();
    _logical_device->queue_submit(&vk_command_buffer, 1, queue, wait_for_semaphores, signal_semaphores, signal_fence);
}

void VulkanDeviceContext::set_debug_name(const std::string& name, VkObjectType type, uint64_t handle)
{
    _logical_device->set_debug_name(name, type, handle);
}

VkBool32 VulkanDeviceContext::_validation_message_callback(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT types, const VkDebugUtilsMessengerCallbackDataEXT* callback_data, void* userdata)
{
    std::string msg = "VALIDATION | " + std::string(callback_data->pMessage);
    core::logging::LogManager::write("validation_channel", msg);
    std::cerr << msg << "\n";
    return VK_TRUE;
}

PhysicalDevice* VulkanDeviceContext::_find_physical_device(const std::vector<DeviceFeature>& features)
{
    for(PhysicalDevice* device : _physical_devices)
    {
        if(device->has_features(features))
        {
            return device;
        }
    }

    return nullptr;
}

VkImageView VulkanDeviceContext::_create_image_view(VkImage image, VkFormat format, VkImageViewType type, VkImageAspectFlags aspect, uint32_t mips, uint32_t layers)
{
    VkImageViewCreateInfo create_info = vulkan_helpers::gen_image_view_create_info();
    create_info.image = image;
    create_info.viewType = type;
    create_info.format = format;
    create_info.subresourceRange.aspectMask = aspect;
    create_info.subresourceRange.baseMipLevel = 0;
    create_info.subresourceRange.levelCount = mips;
    create_info.subresourceRange.baseArrayLayer = 0;
    create_info.subresourceRange.layerCount = layers;

    auto* image_view = _logical_device->create_image_view(create_info);

    return image_view;
}

VkSampler VulkanDeviceContext::_create_sampler(void)
{
    VkSamplerCreateInfo create_info = vulkan_helpers::gen_sampler_create_info();
    create_info.magFilter               = VK_FILTER_LINEAR;
    create_info.minFilter               = VK_FILTER_LINEAR;
    create_info.mipmapMode              = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    create_info.addressModeU            = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    create_info.addressModeV            = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    create_info.addressModeW            = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    create_info.mipLodBias              = 1.0f;
    create_info.anisotropyEnable        = VK_FALSE;
    create_info.maxAnisotropy           = 1.0f;
    create_info.compareEnable           = VK_FALSE;
    create_info.compareOp               = VK_COMPARE_OP_ALWAYS;
    create_info.minLod                  = 1.0f;
    create_info.maxLod                  = 1.0f;
    create_info.borderColor             = VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
    create_info.unnormalizedCoordinates = VK_FALSE;

    auto* sampler = _logical_device->create_sampler(create_info);

    return sampler;
}
