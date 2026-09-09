#include "rend/core/frame.h"

#include "rend/core/framebuffer.h"
#include "rend/core/gpu_texture.h"

using namespace rend;

GPUTexture* FrameData::find_render_target(const std::string& name) const
{
    for(const auto& render_target : render_targets)
    {
        if(render_target->name() == name)
        {
            return render_target;
        }
    }

    return nullptr;
}

Framebuffer* FrameData::find_framebuffer(const std::string& name) const
{
    for(const auto& framebuffer : framebuffers)
    {
        if(framebuffer->name() == name)
        {
            return framebuffer;
        }
    }

    return nullptr;
}

