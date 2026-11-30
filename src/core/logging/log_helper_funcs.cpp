#include "rend/core/logging/log_helper_funcs.h"

#include "rend/core/draw_item.h"
#include "rend/core/framebuffer.h"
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

//std::string rend::core::logging::to_string(const rend::AttachmentInfo& info)
//{
//    std::string str = "{ ";
//    str += "format: " + FormatNames[static_cast<int>(info.format)] + ", ";
//    str += "samples: " + MSAASamplesNames[static_cast<int>(info.samples)] + ", ";
//    str += "load_op: " + LoadOpNames[static_cast<int>(info.load_op)] + ", ";
//    str += "store_op: " + StoreOpNames[static_cast<int>(info.store_op)] + ", ";
//    str += "stencil_load op: " + LoadOpNames[static_cast<int>(info.stencil_load_op)] + ", ";
//    str += "stencil_store op: " + StoreOpNames[static_cast<int>(info.stencil_store_op)] + ", ";
//    str += "initial_layout: " + ImageLayoutNames[static_cast<int>(info.initial_layout)] + ", ";
//    str += "final_layout: " + ImageLayoutNames[static_cast<int>(info.final_layout)];
//    str += " }";
//
//    return str;
//}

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

//std::string rend::core::logging::to_string(const rend::FramebufferInfo& info)
//{
//    std::string str = "{ ";
//    str += "width: " + std::to_string(info.width) + ", ";
//    str += "height: " + std::to_string(info.height) + ", ";
//    str += "depth: " + std::to_string(info.depth) + ", ";
//    str += "layers: " + std::to_string(info.layers) + ", ";
//    str += "use size ratio: " + std::to_string(static_cast<int>(info.use_size_ratio)) + ", ";
//    str += "size ratio: " + SizeRatioNames[static_cast<int>(info.use_size_ratio)] + ", ";
//    str += "render pass: " + info.render_pass->name() + ", ";
//    str += "render targets: { ";
//    for(const auto& render_target : info.named_render_targets)
//    {
//        str += render_target + ", ";
//    }
//    str += " }";
//    str += " }";
//
//    return str;
//}

//std::string rend::core::logging::to_string(const rend::PerPassData& ppd)
//{
//    std::string str = "{ ";
//    //str += "framebuffer: " + ppd.framebuffer->name() + ", ";
//    str += "colour attachments : { ";
//    for(size_t i = 0; i < ppd.colour_attachment_count; ++i)
//    {
//        str += ppd.colour_attachments[i].name() + ", ";
//    }
//    str += "}, ";
//    str += "colour clear: " + to_string(ppd.colour_clear) + ", ";
//    str += "depth clear: " + to_string(ppd.depth_clear) + ", ";
//    str += "render area: " + to_string(ppd.render_area);
//    str += " }";
//
//    return str;
//}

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

//std::string rend::core::logging::to_string(const rend::SubPassDescription& subpass_description)
//{
//    std::string str = "{ ";
//
//    str += "bind point: " + to_string(subpass_description.bind_point) + ", ";
//    str += "colour attachments: { ";
//    for(const auto& idx : subpass_description.colour_attachment_infos)
//    {
//        str += std::to_string(idx) + ", ";
//    }
//    str += "}, ";
//
//    str += "input attachments: { ";
//    for(const auto& idx : subpass_description.input_attachment_infos)
//    {
//        str += std::to_string(idx) + ", ";
//    }
//    str += "}, ";
//
//    str += "resolve attachments: { ";
//    for(const auto& idx : subpass_description.resolve_attachment_infos)
//    {
//        str += std::to_string(idx) + ", ";
//    }
//    str += "}, ";
//
//    str += "preserve attachments: { ";
//    for(const auto& idx : subpass_description.preserve_attachments)
//    {
//        str += std::to_string(idx) + ", ";
//    }
//    str += "}, ";
//
//    if (subpass_description.depth_stencil_attachment)
//    {
//        str += "depth attachment: " + std::to_string(*subpass_description.depth_stencil_attachment);
//    }
//    else
//    {
//        str += "depth attachment: none";
//    }
//
//    str += " }";
//    return str;
//}

//std::string rend::core::logging::to_string(const rend::RenderPassInfo& info)
//{
//    std::string str = "{ ";
//
//    str += "attachments: { ";
//    for(const auto& attachment_info : info.attachment_infos)
//    {
//        str += to_string(attachment_info) + ", ";
//    }
//    str += " }, ";
//
//    str += "subpasses: { ";
//    for(const auto& subpass : info.subpasses)
//    {
//        str += to_string(subpass) + ", ";
//    }
//    str += " }";
//
//    str += " }";
//
//    return str;
//}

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
