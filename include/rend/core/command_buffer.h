#ifndef REND_CORE_COMMAND_BUFFER_H
#define REND_CORE_COMMAND_BUFFER_H

#include "rend/rend_api.h"
#include "rend/core/gpu_resource.h"
#include "rend/core/rend_defs.h"
#include "rend/core/descriptor_update_rate.h"

#include <array>
#include <vector>

namespace rend
{

class DescriptorSet;
class GPUBuffer;
class GPUTexture;
class Pipeline;
class PipelineLayout;
struct PerPassData;

enum class CommandBufferState
{
    INVALID,
    INITIAL,
    RECORDING,
    EXECUTABLE,
    SUBMITTED
};

class REND_API CommandBuffer : public GPUResource
{
public:
    CommandBuffer(const std::string& name)
        :
            GPUResource(name)
    {
    }

    virtual ~CommandBuffer(void) = default;

    virtual CommandBufferState get_state(void) const = 0;

    virtual void reset(void) = 0;
    virtual void bind_descriptor_sets(PipelineBindPoint bind_point, const PipelineLayout& pipeline_layout, const std::array<const DescriptorSet*, DescriptorUpdateRate::Count> descriptor_sets) = 0;
    virtual void bind_descriptor_set(PipelineBindPoint bind_point, const PipelineLayout& pipeline_layout, const DescriptorSet& descriptor_set) = 0;
    virtual void bind_pipeline(PipelineBindPoint bind_point, const Pipeline& pipeline) = 0;
    virtual void bind_vertex_buffer(const GPUBuffer& vertex_buffer) = 0;
    virtual void bind_index_buffer(const GPUBuffer& index_buffer) = 0;
    virtual void blit(const GPUTexture& src, const GPUTexture& dst, ImageLayout src_layout, ImageLayout dst_layout) = 0;
    virtual void copy(const GPUBuffer& src, const GPUBuffer& dst, const BufferBufferCopyInfo& info) = 0;
    virtual void copy(const GPUBuffer& src, const GPUTexture& dst, const BufferImageCopyInfo& info) = 0;
    virtual void copy(const GPUTexture& src, const GPUTexture& dst, const ImageImageCopyInfo& info) = 0;
    virtual void draw(uint32_t vertex_count, uint32_t instance_count, uint32_t first_vertex, uint32_t first_instance) = 0;
    virtual void draw_indexed(uint32_t index_count, uint32_t instance_count, uint32_t first_index, int32_t vertex_offset, uint32_t first_instance) = 0;
    virtual void push_constant(const PipelineLayout& layout, ShaderStages stages, uint32_t offset, size_t size, const void* data) = 0;
    virtual void set_viewport(const ViewportInfo& viewport) = 0;
    virtual void set_viewports(const std::vector<ViewportInfo>& viewports) = 0;
    virtual void set_scissor(const ViewportInfo& scissor) = 0;
    virtual void set_scissors(const std::vector<ViewportInfo>& scissors) = 0;
    virtual void begin_render(const PerPassData& per_pass_data) = 0;
    virtual void end_render(void) = 0;
    virtual void transition_image(GPUTexture& texture, PipelineStages src_stages, PipelineStages dst_stages, ImageLayout old_layout, ImageLayout new_layout) const = 0;
    virtual void pipeline_barrier(const PipelineBarrierInfo& info) const = 0;

protected:
    const Pipeline* m_bound_pipeline{ nullptr };
    const PipelineLayout* m_bound_pipeline_layout{ nullptr };
    std::array<const DescriptorSet*, DescriptorUpdateRate::Count> m_bound_descriptor_sets{};
};

}

#endif
