#ifndef REND_CORE_ATTACHMENT_INFO_H
#define REND_CORE_ATTACHMENT_INFO_H

#pragma once

#include "rend/core/rend_defs.h"

#include <string>

namespace rend
{
    struct AttachmentInfo
    {
        std::string name;
        LoadOp load_op;
        StoreOp store_op;
        ColourClear colour_clear_value;
        DepthStencilClear depth_stencil_clear;
        bool is_readonly{ false };

        bool discards_content(void) const;
    };
}

#endif
