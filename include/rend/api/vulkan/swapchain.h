#ifndef REND_API_VULKAN_SWAPCHAIN_H
#define REND_API_VULKAN_SWAPCHAIN_H

#include "rend/api/vulkan/swapchain_present.h"
#include "rend/api/vulkan/vulkan_texture.h"
#include "rend/core/containers/data_pool.h"
#include "rend/core/rend_defs.h"
#include "rend/core/texture_info.h"

#include <stdint.h>
#include <string>
#include <vector>
#include <vulkan/vulkan.h>

namespace rend
{

class VulkanDeviceContext;
enum class QueueType;
struct SwapchainAcquire;

class Swapchain
{
public:
    explicit Swapchain(uint32_t desired_images, VulkanDeviceContext& ctx);
    ~Swapchain(void);
    Swapchain(const Swapchain&)            = delete;
    Swapchain(Swapchain&&)                 = delete;
    Swapchain& operator=(const Swapchain&) = delete;
    Swapchain& operator=(Swapchain&&)      = delete;

    StatusCode recreate(void);

    // Accessors
    VkExtent2D     get_extent(void) const;
    Format         get_format(void) const;
    VkSwapchainKHR vk_handle(void) const;
    const VulkanTexture& get_backbuffer(uint32_t backbuffer_idx) const;
    TextureInfo get_backbuffer_texture_info(void) const;
    const SwapchainPresent& get_present_resources(const SwapchainAcquire& acquire) const;

    // Mutators
    StatusCode acquire(SwapchainAcquire& acquire_resource);
    StatusCode present(QueueType type /*, const std::vector<Semaphore*>& wait_sems */);

private:
    StatusCode         _create(void);
    void               _clean_up_images(void);
    StatusCode         _get_images(void);
    TextureHandle      _register_swapchain_image(const std::string& name, VkImage image);
    void               _unregister_swapchain_image(TextureHandle texture_handle);

    static VkSurfaceFormatKHR _find_surface_format(const std::vector<VkSurfaceFormatKHR>& surface_formats);
    static VkPresentModeKHR   _find_present_mode(const std::vector<VkPresentModeKHR>& present_modes);
    static uint32_t           _find_image_count(uint32_t desired_images, const VkSurfaceCapabilitiesKHR& surface_caps);

private:
    uint32_t             _desired_image_count { 0 };
    uint32_t             _image_idx { 0 };
    uint32_t             _create_count{ 0 };
    VkSurfaceFormatKHR   _surface_format {};
    VkPresentModeKHR     _present_mode { VK_PRESENT_MODE_IMMEDIATE_KHR };
    VkSwapchainKHR       _vk_swapchain { VK_NULL_HANDLE };
    VkExtent2D           _vk_extent {};
    rend::TextureInfo    _backbuffer_texture_info{};
    VulkanDeviceContext* _ctx{ nullptr };

    struct
    {
        std::vector<VkImage>               vk_swapchain_images;
        std::vector<TextureHandle>         backbuffer_handles;
        std::vector<SwapchainPresent>      swapchain_presents;
        rend::DataPool<VulkanTexture, 8>   backbuffer_textures;
    } _backbuffer_resources;
};

}

#endif
