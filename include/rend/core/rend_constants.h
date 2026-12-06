#ifndef REND_CONSTANTS_H
#define REND_CONSTANTS_H

#include <cstdint>
#include <cstddef>
#include <string_view>

namespace rend
{

namespace constants
{
    constexpr size_t max_blend_constants{ 4 };
    constexpr size_t max_dynamic_states{ 8 };
    constexpr size_t max_framebuffer_attachments{ 8 };
    constexpr size_t max_subpasses{ 8 };
    constexpr size_t max_vertex_attributes{ 8 };
    constexpr size_t max_viewports{ 8 };
    constexpr size_t max_scissors{ 8 };

    constexpr size_t max_material_draw_pass{ 8 };
    constexpr size_t max_descriptor_set_bindings{ 32 };
    constexpr size_t max_render_graph_passes{ 32 };
    constexpr size_t max_explicit_resource_usages_per_pass{ 16 };
    constexpr size_t max_resource_usages_per_pass{ max_framebuffer_attachments + max_explicit_resource_usages_per_pass + 1 };

    constexpr std::string_view C_BACKBUFFER_NAME = "backbuffer";
}

}

#endif
