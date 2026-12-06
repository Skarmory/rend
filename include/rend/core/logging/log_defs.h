#ifndef REND_CORE_LOGGING_LOG_DEFS_H
#define REND_CORE_LOGGING_LOG_DEFS_H

#include <string>
#include <string_view>

namespace rend::core::logging
{
    static const std::string C_RENDERER_LOG_FILE_NAME{ "renderer.log" };
    static const std::string C_RENDERER_LOG_CHANNEL_NAME{ "renderer_channel" };
    static const std::string C_DEVICE_LOG_CHANNEL_NAME{ "device_channel" };
}

#endif

