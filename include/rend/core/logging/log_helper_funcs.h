#ifndef REND_CORE_LOGGING_LOG_HELPER_FUNCS_H
#define REND_CORE_LOGGING_LOG_HELPER_FUNCS_H

#include <string>

#include <cstdint>

namespace rend
{

struct BufferInfo;
struct DepthStencilClear;
struct RenderArea;
struct RGBA;
struct TextureInfo;

enum class BufferUsage : uint32_t;
enum class PipelineBindPoint;

}

namespace rend::core::logging
{

std::string to_string(const BufferInfo& info);
std::string to_string(BufferUsage usage);
std::string to_string(const DepthStencilClear& clear);
std::string to_string(PipelineBindPoint bind_point);
std::string to_string(const RenderArea& area);
std::string to_string(const RGBA& rgba);
std::string to_string(const TextureInfo& info);

}

#endif
