#ifndef REND_CORE_DESCRIPTOR_UPDATE_RATE_H
#define REND_CORE_DESCRIPTOR_UPDATE_RATE_H

#include <cstdint>
#include <cstddef>

namespace rend
{
    /** These values correspond with the shader layout "set" bindings.
     *
     *  Ordered from least to most frequently changing: binding a set leaves lower-numbered sets bound (provided
     *  pipeline layouts are compatible up to that set), so frequently changing data belongs in higher sets.
     *  Per-draw data goes in push constants rather than a descriptor set. Four sets is also the minimum
     *  maxBoundDescriptorSets Vulkan guarantees.
     *
     *  PerFrame:    data shared by everything in a frame (e.g. time, global settings).
     *  PerView:     data for one camera/viewpoint (e.g. view/projection matrices, the lights visible from it).
     *  PerPass:     resources specific to one render pass (e.g. a shadow map or G-buffer it samples).
     *  PerMaterial: material parameters and textures.
     */
    enum DescriptorUpdateRate
    {
        PerFrame    = 0,
        PerView     = 1,
        PerPass     = 2,
        PerMaterial = 3,
        Count
    };
}

#endif
