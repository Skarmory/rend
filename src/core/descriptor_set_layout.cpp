#include "rend/core/descriptor_set_layout.h"

#include <utility>

using namespace rend;

DescriptorSetLayout::DescriptorSetLayout(const std::string& name, DescriptorSetLayoutInfo info)
    :
        GPUResource(name),
        _info(std::move(info))
{
}

const DescriptorSetLayoutInfo& DescriptorSetLayout::get_info(void) const
{
    return _info;
}

DescriptorUpdateRate DescriptorSetLayout::get_update_rate(void) const
{
    return _info.update_rate;
}

const DescriptorSetLayoutBinding* DescriptorSetLayout::get_layout_binding(uint32_t binding_slot) const
{
    for(const auto& layout_binding : _info.layout_bindings)
    {
        if(layout_binding.binding == binding_slot)
        {
            return &layout_binding;
        }
    }

    return nullptr;
}
