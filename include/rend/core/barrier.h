#ifndef REND_CORE_BARRIER_H
#define REND_CORE_BARRIER_H

#pragma once

#include "rend/core/resource_access.h"

#include <string>

namespace rend
{
    struct ResourceBarrier
    {
        std::string resource_name;
        ResourceAccess src_access;
        ResourceAccess dst_access;
        bool discard_content{};
    };
}

#endif
