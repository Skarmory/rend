#ifndef REND_PHYSICAL_DEVICE_H
#define REND_PHYSICAL_DEVICE_H

#include "rend/api/vulkan/device_features.h"
#include "rend/api/vulkan/queue_family.h"

#include <stdint.h>
#include <vector>
#include <vulkan/vulkan.h>

namespace rend
{

class LogicalDevice;
class VulkanInstance;

class PhysicalDevice
{
public:
    PhysicalDevice(const VulkanInstance& vk_instance, uint32_t physical_device_index, VkPhysicalDevice physical_device);
    ~PhysicalDevice(void)                            = default;
    PhysicalDevice(const PhysicalDevice&)            = delete;
    PhysicalDevice(PhysicalDevice&&)                 = delete;
    PhysicalDevice& operator=(const PhysicalDevice&) = delete;
    PhysicalDevice& operator=(PhysicalDevice&&)      = delete;

    LogicalDevice* create_logical_device(const VkQueueFlags queue_flags, const std::vector<DeviceFeature>& desired_features);

    uint32_t                                get_index(void) const;
    const PhysicalDeviceFeatures&           get_features(void) const;
    VkPhysicalDevice                        get_handle(void) const;
    const std::vector<VkSurfaceFormatKHR>&  get_surface_formats(void) const;
    const std::vector<VkPresentModeKHR>&    get_surface_present_modes(void) const;
    VkSurfaceCapabilitiesKHR                get_surface_capabilities(const VulkanInstance& vk_instance) const;
    const VkPhysicalDeviceMemoryProperties& get_memory_properties(void) const;

    bool has_features(const std::vector<DeviceFeature>& features) const;
    bool has_queues(VkQueueFlags queue_flags) const;

private:
    bool _find_queue_families(VkSurfaceKHR surface);
    bool _find_surface_formats(VkSurfaceKHR surface);
    bool _find_surface_present_modes(VkSurfaceKHR surface);

private:
    uint32_t                         _physical_device_index{};
    VkPhysicalDevice                 _vk_physical_device{ VK_NULL_HANDLE };
    VkPhysicalDeviceProperties       _vk_physical_device_properties{};
    VkPhysicalDeviceMemoryProperties _vk_physical_device_memory_properties{};
    PhysicalDeviceFeatures           _features;

    std::vector<VkSurfaceFormatKHR>  _vk_surface_formats;
    std::vector<VkPresentModeKHR>    _vk_present_modes;

    std::vector<QueueFamily>         _queue_families;
    std::vector<QueueFamily*>        _graphics_queue_families;
    std::vector<QueueFamily*>        _present_queue_families;
};

}

#endif
