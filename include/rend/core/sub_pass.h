//#ifndef REND_CORE_SUB_PASS_H
//#define REND_CORE_SUB_PASS_H
//
//#include "rend/rend_api.h"
//#include "rend/core/gpu_resource.h"
//
//#include <cstdint>
//#include <string>
//
//namespace rend
//{
//
//class CommandBuffer;
//class Pipeline;
//
//struct SubPassInfo
//{
////    const RenderPass* render_pass{ nullptr };
////    const ShaderSet*  shader_set{ nullptr };
//    Pipeline*   pipeline{ nullptr };
//    uint32_t          subpass_index{ 0 };
//};
//
//class REND_API SubPass : public GPUResource//, public RendObject
//{
//    friend class DrawPass;
//
//    public:
//        SubPass(const std::string& name, const SubPassInfo& info);
//        ~SubPass(void) = default;
//
//        [[nodiscard]] Pipeline& get_pipeline(void) const;
//        //[[nodiscard]] const ShaderSet& get_shader_set(void) const;
//        uint32_t   get_index(void) const;
//
//        void begin(CommandBuffer& command_buffer);
//
//    private:
//        SubPassInfo _info{};
//};
//
//}
//
//#endif
