#include "rend/core/resource_access.h"

#include <array>
#include <stdexcept>

using namespace rend;

namespace
{
    constexpr std::array<std::string_view, static_cast<size_t>(ResourceAccess::COUNT)> resource_access_names =
    {
        "UNDEFINED",
        "COLOUR_ATTACHMENT_WRITE",
        "COLOUR_ATTACHMENT_READ",
        "COLOUR_ATTACHMENT_READ_WRITE",
        "DEPTH_STENCIL_WRITE",
        "DEPTH_STENCIL_READ",
        "SAMPLED_VERTEX",
        "SAMPLED_FRAGMENT",
        "SAMPLED_COMPUTE",
        "STORAGE_READ_COMPUTE",
        "STORAGE_WRITE_COMPUTE",
        "STORAGE_READ_WRITE_COMPUTE",
        "UNIFORM_READ_VERTEX",
        "UNIFORM_READ_FRAGMENT",
        "UNIFORM_READ_COMPUTE",
        "TRANSFER_SRC",
        "TRANSFER_DST",
        "ACQUIRE",
        "PRESENT",
    };

    static_assert(resource_access_names[static_cast<uint32_t>(ResourceAccess::COUNT) - 1] == "PRESENT");
}


ResourceAccessInfo rend::get_access_info(ResourceAccess resource_access)
{
    switch (resource_access)
    {
        case ResourceAccess::UNDEFINED:
            return
            {
                .pipeline_stages = PipelineStage::PIPELINE_STAGE_NONE,
                .memory_accesses = MemoryAccess::NO_ACCESS,
                .image_layout = ImageLayout::UNDEFINED,
                .is_write = false
            };

        case ResourceAccess::COLOUR_ATTACHMENT_WRITE:
            return
            {
                .pipeline_stages = PipelineStage::PIPELINE_STAGE_COLOUR_OUTPUT,
                .memory_accesses = MemoryAccess::COLOUR_ATTACHMENT_WRITE,
                .image_layout = ImageLayout::COLOUR_ATTACHMENT,
                .is_write = true 
            };

        case ResourceAccess::COLOUR_ATTACHMENT_READ:
            return
            {
                .pipeline_stages = PipelineStage::PIPELINE_STAGE_COLOUR_OUTPUT,
                .memory_accesses = MemoryAccess::COLOUR_ATTACHMENT_READ,
                .image_layout = ImageLayout::COLOUR_ATTACHMENT,
                .is_write = false
            };

        case ResourceAccess::COLOUR_ATTACHMENT_READ_WRITE:
            return
            {
                .pipeline_stages = PipelineStage::PIPELINE_STAGE_COLOUR_OUTPUT,
                .memory_accesses = MemoryAccess::COLOUR_ATTACHMENT_READ | MemoryAccess::COLOUR_ATTACHMENT_WRITE,
                .image_layout = ImageLayout::COLOUR_ATTACHMENT,
                .is_write = true 
            };

        case ResourceAccess::DEPTH_STENCIL_WRITE:
            return
            {
                .pipeline_stages = PipelineStage::PIPELINE_STAGE_EARLY_FRAGMENT_TEST | PipelineStage::PIPELINE_STAGE_LATE_FRAGMENT_TEST,
                .memory_accesses = MemoryAccess::DEPTH_STENCIL_ATTACHMENT_WRITE | MemoryAccess::DEPTH_STENCIL_ATTACHMENT_READ,
                .image_layout = ImageLayout::DEPTH_STENCIL_ATTACHMENT,
                .is_write = true 
            };

        case ResourceAccess::DEPTH_STENCIL_READ:
            return
            {
                .pipeline_stages = PipelineStage::PIPELINE_STAGE_EARLY_FRAGMENT_TEST | PipelineStage::PIPELINE_STAGE_LATE_FRAGMENT_TEST,
                .memory_accesses = MemoryAccess::DEPTH_STENCIL_ATTACHMENT_READ,
                .image_layout = ImageLayout::DEPTH_STENCIL_ATTACHMENT_READ_ONLY,
                .is_write = false
            };

        case ResourceAccess::SAMPLED_VERTEX:
            return
            {
                .pipeline_stages = PipelineStage::PIPELINE_STAGE_VERTEX_SHADER,
                .memory_accesses = MemoryAccess::SHADER_READ,
                .image_layout = ImageLayout::SHADER_READ_ONLY,
                .is_write = false
            };

        case ResourceAccess::SAMPLED_FRAGMENT:
            return
            {
                .pipeline_stages = PipelineStage::PIPELINE_STAGE_FRAGMENT_SHADER,
                .memory_accesses = MemoryAccess::SHADER_READ,
                .image_layout = ImageLayout::SHADER_READ_ONLY,
                .is_write = false
            };

        case ResourceAccess::SAMPLED_COMPUTE:
            return
            {
                .pipeline_stages = PipelineStage::PIPELINE_STAGE_COMPUTE_SHADER,
                .memory_accesses = MemoryAccess::SHADER_READ,
                .image_layout = ImageLayout::SHADER_READ_ONLY,
                .is_write = false
            };

        case ResourceAccess::STORAGE_READ_COMPUTE:
            return
            {
                .pipeline_stages = PipelineStage::PIPELINE_STAGE_COMPUTE_SHADER,
                .memory_accesses = MemoryAccess::SHADER_READ,
                .image_layout = ImageLayout::GENERAL,
                .is_write = false
            };

        case ResourceAccess::STORAGE_WRITE_COMPUTE:
            return
            {
                .pipeline_stages = PipelineStage::PIPELINE_STAGE_COMPUTE_SHADER,
                .memory_accesses = MemoryAccess::SHADER_WRITE,
                .image_layout = ImageLayout::GENERAL,
                .is_write = true 
            };

        case ResourceAccess::STORAGE_READ_WRITE_COMPUTE:
            return
            {
                .pipeline_stages = PipelineStage::PIPELINE_STAGE_COMPUTE_SHADER,
                .memory_accesses = MemoryAccess::SHADER_READ | MemoryAccess::SHADER_WRITE,
                .image_layout = ImageLayout::GENERAL,
                .is_write = true 
            };

        case ResourceAccess::UNIFORM_READ_VERTEX:
            return
            {
                .pipeline_stages = PipelineStage::PIPELINE_STAGE_VERTEX_SHADER,
                .memory_accesses = MemoryAccess::UNIFORM_READ,
                .image_layout = ImageLayout::UNDEFINED,
                .is_write = false
            };

        case ResourceAccess::UNIFORM_READ_FRAGMENT:
            return
            {
                .pipeline_stages = PipelineStage::PIPELINE_STAGE_FRAGMENT_SHADER,
                .memory_accesses = MemoryAccess::UNIFORM_READ,
                .image_layout = ImageLayout::UNDEFINED,
                .is_write = false
            };

        case ResourceAccess::UNIFORM_READ_COMPUTE:
            return
            {
                .pipeline_stages = PipelineStage::PIPELINE_STAGE_COMPUTE_SHADER,
                .memory_accesses = MemoryAccess::UNIFORM_READ,
                .image_layout = ImageLayout::UNDEFINED,
                .is_write = false
            };

        case ResourceAccess::TRANSFER_SRC:
            return
            {
                .pipeline_stages = PipelineStage::PIPELINE_STAGE_TRANSFER,
                .memory_accesses = MemoryAccess::TRANSFER_READ,
                .image_layout = ImageLayout::TRANSFER_SRC,
                .is_write = false
            };

        case ResourceAccess::TRANSFER_DST:
            return
            {
                .pipeline_stages = PipelineStage::PIPELINE_STAGE_TRANSFER,
                .memory_accesses = MemoryAccess::TRANSFER_WRITE,
                .image_layout = ImageLayout::TRANSFER_DST,
                .is_write = true 
            };

        case ResourceAccess::ACQUIRE:
            return
            {
                .pipeline_stages = PipelineStage::PIPELINE_STAGE_COLOUR_OUTPUT,
                .memory_accesses = MemoryAccess::NO_ACCESS,
                .image_layout = ImageLayout::UNDEFINED,
                .is_write = false
            };

        case ResourceAccess::PRESENT:
            return
            {
                .pipeline_stages = PipelineStage::PIPELINE_STAGE_BOTTOM_OF_PIPE,
                .memory_accesses = MemoryAccess::NO_ACCESS,
                .image_layout = ImageLayout::PRESENT,
                .is_write = false
            };
    }

    throw std::runtime_error("Unexpected ResourceAccess type: COUNT");
}

ResourceAccess rend::get_colour_attachment_access(LoadOp load_op)
{
    switch (load_op)
    {
        case LoadOp::LOAD:
            return ResourceAccess::COLOUR_ATTACHMENT_READ_WRITE;
        case LoadOp::CLEAR:
        case LoadOp::DONT_CARE:
            return ResourceAccess::COLOUR_ATTACHMENT_WRITE;
    }

    throw std::runtime_error("Unknown colour attachment load op.");
}

ResourceAccess rend::get_depth_attachment_access(bool is_readonly)
{
    if (is_readonly)
    {
        return ResourceAccess::DEPTH_STENCIL_READ;
    }

    return ResourceAccess::DEPTH_STENCIL_WRITE;
}

std::string_view rend::to_string(ResourceAccess resource_access)
{
    return ::resource_access_names[static_cast<uint32_t>(resource_access)];
}
