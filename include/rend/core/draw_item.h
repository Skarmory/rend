#ifndef REND_CORE_DRAW_ITEM_H
#define REND_CORE_DRAW_ITEM_H

#include "rend/rend_api.h"
#include "rend/core/rend_defs.h"

#include <array>
#include <glm/glm.hpp>
#include <optional>
#include <string>

namespace rend
{

class DescriptorSet;
class Framebuffer;
class GPUBuffer;
class Material;
class Mesh;
class View;

//struct PerViewData
//{
//    GPUBuffer*     camera_data_uniform_buffer;
//    GPUBuffer*     light_data_uniform_buffer;
//    DescriptorSet* descriptor_set;
//};

struct Attachment
{
    const GPUTexture* texture;
    LoadOp load_op;
    StoreOp store_op;
    ColourClear colour_clear_value;
    DepthStencilClear depth_stencil_clear;
};

struct AttachmentInfo
{
    std::string name;
    LoadOp load_op;
    StoreOp store_op;
    ColourClear colour_clear_value;
    DepthStencilClear depth_stencil_clear;
};

struct PerPassData
{
    //const Framebuffer* framebuffer{ nullptr };
    //const GPUTexture*  attachments[rend::constants::max_framebuffer_attachments];
    //size_t             attachments_count{ 0 };
    //ColourClear        colour_clear;
    //DepthStencilClear  depth_clear;

    RenderArea render_area;
    std::array<Attachment, constants::max_framebuffer_attachments> colour_attachments;
    uint32_t colour_attachment_count;
    std::optional<Attachment> depth_attachment;
    ViewportInfo viewport;
};

struct PerDrawData // Push constant
{
    void* data;
    size_t bytes;
    ShaderStages stages;
};

struct DrawItem
{
    Mesh* mesh{ nullptr };
    View* view{ nullptr };
    Material* material{ nullptr };
    PerDrawData per_draw_data;
};

}

#endif
