#include "rend/core/logging/log_helper_funcs.h"

#include "rend/core/draw_item.h"
#include "rend/core/gpu_buffer.h"
#include "rend/core/gpu_texture.h"
#include "rend/core/rend_defs.h"
#include "rend/core/render_pass.h"
#include "rend/core/texture_info.h"

#include <cstdint>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

using namespace rend::core::logging;

namespace
{
    std::string buffer_usage_to_string(rend::BufferUsage usage)
    {
        switch(usage)
        {
            case rend::BufferUsage::NONE: return "NONE";
            case rend::BufferUsage::TRANSFER_SRC: return "TRANSFER_SRC";
            case rend::BufferUsage::TRANSFER_DST: return "TRANSFER_DST";
            case rend::BufferUsage::VERTEX_BUFFER: return "VERTEX_BUFFER";
            case rend::BufferUsage::INDEX_BUFFER: return "INDEX_BUFFER";
            case rend::BufferUsage::UNIFORM_BUFFER: return "UNIFORM_BUFFER";
            default: return "";
        }
    }

    std::string image_usage_to_string(rend::ImageUsage usage)
    {
        switch (usage)
        {
            case rend::ImageUsage::NONE: return "NONE";
            case rend::ImageUsage::TRANSFER_SRC: return "TRANSFER_SRC";
            case rend::ImageUsage::TRANSFER_DST: return "TRANSFER_DST";
            case rend::ImageUsage::SAMPLED: return "SAMPLED";
            case rend::ImageUsage::DEPTH_STENCIL: return "DEPTH_STENCIL";
            case rend::ImageUsage::COLOUR_ATTACHMENT: return "COLOUR_ATTACHMENT";
            default: return "";
        }
    }
}

std::string rend::core::logging::to_string(const rend::BufferInfo& info)
{
    std::string str = "{ ";
    str += "element count: " + std::to_string(info.element_count) + ", ";
    str += "element size: " + std::to_string(info.element_size) + ", ";
    str += "usage: " + to_string(info.usage) + " }";
    return str;
}

std::string rend::core::logging::to_string(const rend::DepthStencilClear& clear)
{
    std::string str = "{ depth: " + std::to_string(clear.depth) + ", stencil: " + std::to_string(clear.stencil)  + " }";
    return str;
}

std::string rend::core::logging::to_string(rend::BufferUsage usage)
{
    if(usage == rend::BufferUsage::NONE)
    {
        return "NONE";
    }

    std::string ret;
    int flag_check = 1;
    while(flag_check != 0)
    {
        if((flag_check & static_cast<int>(usage)) != 0)
        {
            ret += " " + ::buffer_usage_to_string(static_cast<rend::BufferUsage>(flag_check));
        }

        flag_check <<= 1;
    }

    return ret;
}

std::string rend::core::logging::to_string(PipelineBindPoint bind_point)
{
    switch(bind_point)
    {
        case PipelineBindPoint::GRAPHICS: return "GRAPHICS";
        case PipelineBindPoint::COMPUTE: return "COMPUTE"; 
        default: return "";
    }
}

std::string rend::core::logging::to_string(const rend::RenderArea& area)
{
    std::string str = "{ w: " + std::to_string(area.w) + ", h: " + std::to_string(area.h) + " }";
    return str;
}

std::string rend::core::logging::to_string(const rend::RGBA& rgba)
{
    std::string str = "{ r: " + std::to_string(rgba.r) + ", g: " + std::to_string(rgba.g) + ", b:" + std::to_string(rgba.b) + ", a: " + std::to_string(rgba.a) + " }";
    return str;
}

std::string rend::core::logging::to_string(const rend::TextureInfo& info)
{
    std::string str = "{ ";
    str += "w: " + std::to_string(info.width) + ", ";
    str += "h: " + std::to_string(info.height) + ", ";
    str += "d: " + std::to_string(info.depth) + ", ";
    str += "mips: " + std::to_string(info.mips) + ", ";
    str += "layers: " + std::to_string(info.layers) + ", ";
    str += "format: " + FormatNames[static_cast<uint32_t>(info.format)] + ", ";
    str += "layout: " + ImageLayoutNames[static_cast<uint32_t>(info.layout)] + ", ";
    str += "msaa: " + MSAASamplesNames[static_cast<uint32_t>(info.samples)] + ", ";
    str += "usage: " + ::image_usage_to_string(info.usage) + ", ";
    return str;
}
