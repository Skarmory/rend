#ifndef REND_CORE_RESOURCE_USAGE_H
#define REND_CORE_RESOURCE_USAGE_H

#pragma once

#include "rend/core/resource_access.h"

#include <string>

namespace rend
{
    /* Defines a resource used by a render pass, and how it's accessed.
     */
    struct ResourceUsageInfo
    {
        std::string name;
        ResourceAccess access;
        bool discard_content{};
    };
}

#endif
