#include "rend/core/material.h"

#include "rend/core/descriptor_set.h"
#include "rend/core/draw_pass.h"
#include "rend/core/renderer.h"
#include "rend/core/render_pass.h"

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

    for (int i = 0; i < _info.descriptors_count; ++i)
    {
        _descriptor_set->bind_resource(_info.descriptors[i]);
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

std::span<DrawPass* const> Material::get_draw_passes(void) const
{
    return _info.draw_passes;
}

uint32_t Material::get_draw_passes_count(void) const
{
    return _info.draw_passes_count;
}

bool Material::has_draw_pass(const RenderPass& render_pass) const
{
    for (uint32_t i = 0; i < _info.draw_passes_count; ++i)
    {
        auto* draw_pass = _info.draw_passes[i];
        if (draw_pass->name() == render_pass.get_name())
        {
            return true;
        }
    }

    return false;
}
