#include "rend/core/renderer.h"

#include "rend/api/vulkan/vulkan_renderer.h"

#include "rend/core/containers/data_array_iterator.h"
#include "rend/core/descriptor_update_rate.h"
#include "rend/core/draw_item.h"
#include "rend/core/draw_pass.h"
#include "rend/core/material.h"
#include "rend/core/mesh.h"
#include "rend/core/pipeline_layout.h"
#include "rend/core/rend.h"
#include "rend/core/rend_object.h"
#include "rend/core/render_pass.h"
#include "rend/core/shader_set.h"
#include "rend/core/view.h"

#include <array>
#include <cassert>
#include <cstddef>
#include <functional>
#include <string>

using namespace rend;

namespace rend
{
    class DescriptorSetLayout;
}

Renderer* Renderer::_renderer =  nullptr;

void Renderer::create(const RendInitInfo& init_info)
{
    assert(_renderer == nullptr);

    switch(init_info.api)
    {
        case API::API_VULKAN:
            _renderer = new VulkanRenderer;
            _renderer->initialise(init_info);
            break;
    }
}

void Renderer::destroy(void)
{
    _renderer->uninitialise();
    delete _renderer;
    _renderer = nullptr;
}

Renderer& Renderer::get_instance(void)
{
    assert(_renderer != nullptr);
    return *_renderer;
}

Window* Renderer::get_window(void) const
{
    return _window;
}

void Renderer::add_draw_item(const DrawItem& item)
{
    auto* material = item.material;
    auto draw_passes = material->get_draw_passes();

    for (int i = 0; i < material->get_draw_passes_count(); ++i)
    {
        auto* draw_pass = draw_passes[i];
        auto& render_pass = draw_pass->get_render_pass();
        render_pass.add_draw_item(item, *draw_pass);
    }
}

void Renderer::add_pre_render_task(const std::function<void(void)>& func)
{
    _pre_render_queue.push(func);
}

RenderPass* Renderer::create_render_pass(const std::string& name, const RenderPassInfo& info)
{
    auto rend_handle = m_render_passes.allocate(name, info);
    auto* render_pass = m_render_passes.get(rend_handle);
    render_pass->_rend_handle = rend_handle;
    return render_pass;
}

RenderGraph* Renderer::create_render_graph(const std::string& name, const RenderGraphInfo& info)
{
    auto rend_handle = m_render_graphs.allocate(name, info);
    auto* render_graph = m_render_graphs.get(rend_handle);
    render_graph->_rend_handle = rend_handle;
    return render_graph;
}

DrawPass* Renderer::create_draw_pass(const std::string& name, const DrawPassInfo& info)
{
    auto rend_handle = _draw_passes.allocate(name, info);
    auto* draw_pass = _draw_passes.get(rend_handle);
    draw_pass->_rend_handle = rend_handle;
    return draw_pass;
}

Material* Renderer::create_material(const std::string& name, const MaterialInfo& info)
{
    //std::stringstream ss;
    //ss << "Material " << name << " descriptor set";

    // TODO: sort out multiple draw passes and multiple subpasses
    //auto* draw_pass = info.render_strategy->get_draw_passes()[0];
    //auto* subpass = draw_pass->get_subpasses()[0];

    //DescriptorSetInfo ds_info{};
    //ds_info.layout = &subpass->get_shader_set().get_descriptor_set_layout(DescriptorFrequency::MATERIAL);
    //ds_info.set    = DescriptorFrequency::MATERIAL;

    //auto* descriptor_set = static_cast<VulkanDescriptorSet*>(create_descriptor_set(ss.str(), ds_info));

    //if(info.albedo_texture != nullptr)
    //{
    //    descriptor_set->add_texture_binding((int)MaterialBindingSlot::ALBEDO, info.albedo_texture);
    //}

    //write_descriptor_bindings(descriptor_set);

    auto rend_handle = _materials.allocate(name, info);
    auto* material = _materials.get(rend_handle);
    material->_rend_handle = rend_handle;
    return material;
}

Mesh* Renderer::create_mesh(const std::string& name, GPUBuffer* vertex_buffer, GPUBuffer* index_buffer)
{
    auto rend_handle = _meshes.allocate(name, vertex_buffer, index_buffer);
    auto* mesh = _meshes.get(rend_handle);
    mesh->_rend_handle = rend_handle;
    return mesh;
}

ShaderSet* Renderer::create_shader_set(const std::string& name, const ShaderSetInfo& info)
{
    std::array<DescriptorSetLayout*, static_cast<int>(DescriptorUpdateRate::Count)> layouts{};
    for(size_t i = 0; i < info.layouts.size(); ++i)
    {
        auto* layout = info.layouts[i];
        if(layout == nullptr)
        {
            layout = get_descriptor_set_layout("null");
        }

        layouts[i] = layout;
    }

    PipelineLayoutInfo pl_info{};
    pl_info.descriptor_set_layouts = layouts;
    pl_info.push_constant_ranges = info.push_constant_ranges;

    auto* pipeline_layout = create_pipeline_layout(name + " pipeline layout", pl_info);
    auto rend_handle = _shader_sets.allocate(name, info, pipeline_layout);
    auto* rend_shader_set = _shader_sets.get(rend_handle);
    rend_shader_set->_rend_handle = rend_handle;

    return rend_shader_set;
}

View* Renderer::create_view(const std::string& name, const ViewInfo& info)
{
    auto rend_handle = _views.allocate(name, info);
    auto* view = _views.get(rend_handle);
    view->_rend_handle = rend_handle;
    return view;
}

void Renderer::destroy_render_pass(RenderPass* render_pass)
{
    auto rend_handle = render_pass->rend_handle();
    m_render_passes.deallocate(rend_handle);
}

void Renderer::destroy_render_graph(RenderGraph* render_graph)
{
    auto rend_handle = render_graph->rend_handle();
    m_render_passes.deallocate(rend_handle);
}

void Renderer::destroy_draw_pass(DrawPass* draw_pass)
{
    auto rend_handle = draw_pass->rend_handle();
    _draw_passes.deallocate(rend_handle);
}

void Renderer::destroy_material(Material* material)
{
    auto rend_handle = material->rend_handle();
    _materials.deallocate(rend_handle);
}

void Renderer::destroy_mesh(Mesh* mesh)
{
    auto rend_handle = mesh->rend_handle();
    _meshes.deallocate(rend_handle);
}

void Renderer::destroy_shader_set(ShaderSet* shader_set)
{
    auto rend_handle = shader_set->rend_handle();
    _shader_sets.deallocate(rend_handle);
}

void Renderer::destroy_view(View* view)
{
    auto rend_handle = view->rend_handle();
    _views.deallocate(rend_handle);
}

PresentationMode Renderer::get_presentation_mode(void) const
{
    return _presentation_mode;
}

RenderPass* Renderer::get_render_pass(const std::string& name) const
{
    for (const RenderPass& render_pass : m_render_passes)
    {
        if (render_pass.get_name() == name)
        {
            return const_cast<RenderPass*>(&render_pass);
        }
    }

    return nullptr;
}

RenderGraph* Renderer::get_render_graph(const std::string& name) const
{
    for (const RenderGraph& render_graph : m_render_graphs)
    {
        if (render_graph.get_name() == name)
        {
            return const_cast<RenderGraph*>(&render_graph);
        }
    }

    return nullptr;
}

ShaderSet* Renderer::get_shader_set(const std::string& name) const
{
    for(const ShaderSet& shader_set : _shader_sets)
    {
        if(shader_set.name() == name)
        {
            return const_cast<ShaderSet*>(&shader_set);
        }
    }

    return nullptr;
}
