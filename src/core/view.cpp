#include "rend/core/view.h"

#include "rend/core/descriptor_set.h"
#include "rend/core/renderer.h"

#include <sstream>
#include <string>
#include <utility>

using namespace rend;

View::View(const std::string& name, ViewInfo info)
    :
        GPUResource(name),
        _info(std::move(info))
{
    auto& renderer = Renderer::get_instance();

    std::stringstream sstream;
    sstream << name << " descriptor set";

    _descriptor_set = renderer.create_descriptor_set(sstream.str(), *_info.descriptor_set_layout);

    for(auto& descriptor : _info.descriptors)
    {
        _descriptor_set->bind_resource(descriptor);
    }

    _descriptor_set->write_bindings();
}

ViewInfo& View::get_view_info(void)
{
    return _info;
}

DescriptorSet& View::get_descriptor_set(void)
{
    return *_descriptor_set;
}
