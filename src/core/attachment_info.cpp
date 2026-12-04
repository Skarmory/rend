#include "rend/core/attachment_info.h"

using namespace rend;

bool AttachmentInfo::discards_content(void) const
{
    return load_op != LoadOp::LOAD;
}
