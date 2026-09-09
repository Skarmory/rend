#include "rend/core/rend_utils.h"

#include "rend/core/rend_defs.h"

bool rend::is_depth_format(rend::Format format)
{
    return format == rend::Format::D24_S8;
}
