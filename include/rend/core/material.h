#ifndef REND_CORE_MATERIAL_H
#define REND_CORE_MATERIAL_H

#include "rend/rend_api.h"
#include "rend/core/descriptor_set_binding.h"
#include "rend/core/gpu_resource.h"
#include "rend/core/rend_object.h"

#include <array>
#include <cstdint>
#include <span>
#include <string>

namespace rend
{

class DescriptorSet;
class DescriptorSetLayout;
class DrawPass;
class RenderPass;

struct MaterialInfo
{
    DescriptorSetLayout* descriptor_set_layout{ nullptr };
    std::array<DrawPass*, constants::max_material_draw_pass> draw_passes{};
    uint32_t draw_passes_count{ 0 };
    std::array<DescriptorSetBinding, constants::max_descriptor_set_bindings> descriptors{};
    uint32_t descriptors_count{ 0 };
};

class REND_API Material : public GPUResource, public RendObject
{
    public:
        Material(const std::string& name, MaterialInfo info);
        ~Material(void) = default;

        MaterialInfo&  get_material_info(void);
        DescriptorSet& get_descriptor_set(void);

        std::span<DrawPass* const> get_draw_passes(void) const;
        uint32_t get_draw_passes_count(void) const;
        bool has_draw_pass(const RenderPass& render_pass) const;

    private:
        MaterialInfo _info{};
        DescriptorSet* _descriptor_set{ nullptr };
};

}

#endif
