#ifndef REND_CORE_RESOURCE_ACCESS_H
#define REND_CORE_RESOURCE_ACCESS_H

#pragma once

#include "rend/core/rend_defs.h"

#include <string_view>

namespace rend
{
    enum class ResourceAccess
    {
        UNDEFINED,
        COLOUR_ATTACHMENT_WRITE,
        COLOUR_ATTACHMENT_READ,
        COLOUR_ATTACHMENT_READ_WRITE,
        DEPTH_STENCIL_WRITE,
        DEPTH_STENCIL_READ,
        SAMPLED_VERTEX,
        SAMPLED_FRAGMENT,
        SAMPLED_COMPUTE,
        STORAGE_READ_COMPUTE,
        STORAGE_WRITE_COMPUTE,
        STORAGE_READ_WRITE_COMPUTE,
        UNIFORM_READ_VERTEX,
        UNIFORM_READ_FRAGMENT,
        UNIFORM_READ_COMPUTE,
        TRANSFER_SRC,
        TRANSFER_DST,
        ACQUIRE,
        PRESENT,
        COUNT
    };

    struct ResourceAccessInfo
    {
        PipelineStages pipeline_stages{};
        MemoryAccesses memory_accesses{};
        ImageLayout image_layout{};
        bool is_write{};
    };

    ResourceAccessInfo get_access_info(ResourceAccess resource_access);
    ResourceAccess get_colour_attachment_access(LoadOp load_op);
    ResourceAccess get_depth_attachment_access(bool is_readonly);
    std::string_view to_string(ResourceAccess resource_access);
}

#endif
