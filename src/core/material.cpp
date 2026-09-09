#include "rend/core/material.h"

#include "rend/core/descriptor_set.h"
#include "rend/core/renderer.h"

#include <sstream>
#include <utility>

using namespace rend;

Material::Material(const std::string& name, MaterialInfo info)
    :
        GPUResource(name),
        _info(std::move(info))
{
    auto& renderer = Renderer::get_instance();

    std::stringstream sstream;
    sstream << name << " descriptor set";

    _descriptor_set = renderer.create_descriptor_set(sstream.str(), *_info.descriptor_set_layout);

    for(auto& descriptor : _info.descriptors)
    {
        _descriptor_set->bind_resource(descriptor);
    }

    _descriptor_set->write_bindings();
}

MaterialInfo& Material::get_material_info(void)
{
    return _info;
}

DescriptorSet& Material::get_descriptor_set(void)
{
    return *_descriptor_set;
}
