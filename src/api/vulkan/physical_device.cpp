#include "rend/api/vulkan/physical_device.h"

#include "rend/api/vulkan/logical_device.h"
#include "rend/api/vulkan/vulkan_instance.h"

using namespace rend;

PhysicalDevice::PhysicalDevice(const VulkanInstance& vk_instance, uint32_t physical_device_index, VkPhysicalDevice physical_device)
{
    _physical_device_index = physical_device_index;
    _vk_physical_device = physical_device;

    vkGetPhysicalDeviceProperties(_vk_physical_device, &_vk_physical_device_properties);
    vkGetPhysicalDeviceMemoryProperties(_vk_physical_device, &_vk_physical_device_memory_properties);

    VkSurfaceKHR surface = vk_instance.surface();
    _find_queue_families(surface);
    _find_surface_formats(surface);
    _find_surface_present_modes(surface);

    // Set up features supported
    _features.vk_1_1_features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES;
    _features.vk_1_1_features.pNext = &_features.vk_1_2_features;
    _features.vk_1_2_features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
    _features.vk_1_2_features.pNext = &_features.vk_1_3_features;
    _features.vk_1_3_features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
    _features.vk_1_3_features.pNext = nullptr;

    VkPhysicalDeviceFeatures2 device_features =
    {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
        .pNext = &_features.vk_1_1_features,
        .features = _features.vk_1_0_features
    };

    vkGetPhysicalDeviceFeatures2(_vk_physical_device, &device_features);

    _features.vk_1_0_features = device_features.features;
}

LogicalDevice* PhysicalDevice::create_logical_device(const VkQueueFlags queue_flags, const std::vector<DeviceFeature>& desired_features)
{
    QueueFamily* graphics_family = nullptr;
    QueueFamily* present_family = nullptr;

    if((queue_flags & VK_QUEUE_GRAPHICS_BIT) != 0u)
    {
        if(_graphics_queue_families.empty() || _present_queue_families.empty())
        {
            return nullptr;
        }

        graphics_family = _graphics_queue_families[0];
        present_family  = _present_queue_families[0];
    }

    auto* logical_device = new LogicalDevice(*this, graphics_family, present_family, desired_features);

    return logical_device;
}

uint32_t PhysicalDevice::get_index(void) const
{
    return _physical_device_index;
}

const PhysicalDeviceFeatures& PhysicalDevice::get_features(void) const
{
    return _features;
}

VkPhysicalDevice PhysicalDevice::get_handle(void) const
{
    return _vk_physical_device;
}

const std::vector<VkSurfaceFormatKHR>& PhysicalDevice::get_surface_formats(void) const
{
    return _vk_surface_formats;
}

const std::vector<VkPresentModeKHR>& PhysicalDevice::get_surface_present_modes(void) const
{
    return _vk_present_modes;
}

VkSurfaceCapabilitiesKHR PhysicalDevice::get_surface_capabilities(const VulkanInstance& vk_instance) const
{
    VkSurfaceCapabilitiesKHR caps;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(_vk_physical_device, vk_instance.surface(), &caps);

    return caps;
}
const VkPhysicalDeviceMemoryProperties& PhysicalDevice::get_memory_properties(void) const
{
    return _vk_physical_device_memory_properties;
}

bool PhysicalDevice::has_queues(VkQueueFlags queue_flags) const
{
    const bool has_graphics_queue = ((queue_flags & VK_QUEUE_GRAPHICS_BIT) != 0u) ? !_graphics_queue_families.empty()  : true;
    const bool has_present_queue  = !_present_queue_families.empty();

    return has_graphics_queue && has_present_queue;
}

bool PhysicalDevice::has_features(const std::vector<DeviceFeature>& desired_features) const
{
    //PhysicalDeviceFeatures desired_features_built = PhysicalDeviceFeatures::make_device_features(desired_features);


    return _features.has_features(desired_features);
        //::check_features_vk_1_0(check_features, desired_features_built) &&
        //::check_features_vk_1_1(check_features, desired_features_built) &&
        //::check_features_vk_1_2(check_features, desired_features_built);
}

bool PhysicalDevice::_find_queue_families(VkSurfaceKHR surface)
{
    uint32_t count{ 0 };
    std::vector<VkQueueFamilyProperties> queue_family_properties;
    vkGetPhysicalDeviceQueueFamilyProperties(_vk_physical_device, &count, nullptr);

    if(count == 0)
    {
        return false;
    }

    _queue_families.reserve(count);
    queue_family_properties.resize(count);
    vkGetPhysicalDeviceQueueFamilyProperties(_vk_physical_device, &count, queue_family_properties.data());

    for(auto queue_family_index{ 0 }; queue_family_index < queue_family_properties.size(); ++queue_family_index)
    {
        VkBool32 supports_present;
        vkGetPhysicalDeviceSurfaceSupportKHR(_vk_physical_device, queue_family_index, surface, &supports_present);
        _queue_families.emplace_back(queue_family_index, queue_family_properties[queue_family_index], supports_present != 0u);

        QueueFamily* queue_family = &_queue_families[queue_family_index];

        if((queue_family->get_properties().queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0u)
        {
            _graphics_queue_families.push_back(queue_family);
        }

        if(queue_family->supports_present_queue())
        {
            _present_queue_families.push_back(queue_family);
        }
    }

    return true;
}

bool PhysicalDevice::_find_surface_formats(VkSurfaceKHR surface)
{
    uint32_t count{ 0 };
    vkGetPhysicalDeviceSurfaceFormatsKHR(_vk_physical_device, surface, &count, nullptr);

    if(count == 0)
    {
        return false;
    }

   _vk_surface_formats.resize(count);
    vkGetPhysicalDeviceSurfaceFormatsKHR(_vk_physical_device, surface, &count, _vk_surface_formats.data());

    return true;
}

bool PhysicalDevice::_find_surface_present_modes(VkSurfaceKHR surface)
{
    uint32_t count{ 0 };
    vkGetPhysicalDeviceSurfacePresentModesKHR(_vk_physical_device, surface, &count, nullptr);

    if(count == 0)
    {
        return false;
    }

    _vk_present_modes.resize(count);
    vkGetPhysicalDeviceSurfacePresentModesKHR(_vk_physical_device, surface, &count, _vk_present_modes.data());

    return true;
}
