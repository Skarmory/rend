#include "rend/api/vulkan/device_features.h"

#include <algorithm>

using namespace rend;

namespace
{
#define REND_HAS_FEATURE(FEATURE_NAME, VK_FEATURE_NAME) case rend::DeviceFeature::FEATURE_NAME: { return have.VK_FEATURE_NAME == 1u; break; }
    bool has_vk_1_0_feature(const VkPhysicalDeviceFeatures& have, DeviceFeature want)
    {
        switch (want)
        {
            REND_HAS_FEATURE(ROBUST_BUFFER_ACCESS, robustBufferAccess)
            REND_HAS_FEATURE(FULL_DRAW_INDEX_UINT32, fullDrawIndexUint32)
            REND_HAS_FEATURE(IMAGE_CUBE_ARRAY, imageCubeArray)
            REND_HAS_FEATURE(INDEPENDENT_BLEND, independentBlend)
            REND_HAS_FEATURE(GEOMETRY_SHADER, geometryShader)
            REND_HAS_FEATURE(TESSELLATION_SHADER, tessellationShader)
            REND_HAS_FEATURE(SAMPLE_RATE_SHADING, sampleRateShading)
            REND_HAS_FEATURE(DUAL_SRC_BLEND, dualSrcBlend)
            REND_HAS_FEATURE(LOGIC_OP, logicOp)
            REND_HAS_FEATURE(MULTI_DRAW_INDIRECT, multiDrawIndirect)
            REND_HAS_FEATURE(DRAW_INDIRECT_FIRST_INSTANCE, drawIndirectFirstInstance)
            REND_HAS_FEATURE(DEPTH_CLAMP, depthClamp)
            REND_HAS_FEATURE(DEPTH_BIAS_CLAMP, depthBiasClamp)
            REND_HAS_FEATURE(FILL_MODE_NON_SOLID, fillModeNonSolid)
            REND_HAS_FEATURE(DEPTH_BOUNDS, depthBounds)
            REND_HAS_FEATURE(WIDE_LINES, wideLines)
            REND_HAS_FEATURE(LARGE_POINTS, largePoints)
            REND_HAS_FEATURE(ALPHA_TO_ONE, alphaToOne)
            REND_HAS_FEATURE(MULTI_VIEWPORT, multiViewport)
            REND_HAS_FEATURE(SAMPLER_ANISOTROPY, samplerAnisotropy)
            REND_HAS_FEATURE(TEXTURE_COMPRESSION_ETC2, textureCompressionETC2)
            REND_HAS_FEATURE(TEXTURE_COMPRESSION_ASTC_LDR, textureCompressionASTC_LDR)
            REND_HAS_FEATURE(TEXTURE_COMPRESSION_BC, textureCompressionBC)
            REND_HAS_FEATURE(OCCLUSION_QUERY_PRECISE, occlusionQueryPrecise)
            REND_HAS_FEATURE(PIPELINE_STATISTICS_QUERY, pipelineStatisticsQuery)
            REND_HAS_FEATURE(VERTEX_PIPELINE_STORES_AND_ATOMICS, vertexPipelineStoresAndAtomics)
            REND_HAS_FEATURE(FRAGMENT_STORES_AND_ATOMICS, fragmentStoresAndAtomics)
            REND_HAS_FEATURE(SHADER_TESSELLATION_AND_GEOMETRY_POINT_SIZE, shaderTessellationAndGeometryPointSize)
            REND_HAS_FEATURE(SHADER_IMAGE_GATHER_EXTENDED, shaderImageGatherExtended)
            REND_HAS_FEATURE(SHADER_STORAGE_IMAGE_EXTENDED_FORMATS, shaderStorageImageExtendedFormats)
            REND_HAS_FEATURE(SHADER_STORAGE_IMAGE_MULTISAMPLE, shaderStorageImageMultisample)
            REND_HAS_FEATURE(SHADER_STORAGE_IMAGE_READ_WITHOUT_FORMAT, shaderStorageImageReadWithoutFormat)
            REND_HAS_FEATURE(SHADER_STORAGE_IMAGE_WRITE_WITHOUT_FORMAT, shaderStorageImageWriteWithoutFormat)
            REND_HAS_FEATURE(SHADER_UNIFORM_BUFFER_ARRAY_DYNAMIC_INDEXING, shaderUniformBufferArrayDynamicIndexing)
            REND_HAS_FEATURE(SHADER_SAMPLED_IMAGE_ARRAY_DYNAMIC_INDEXING, shaderSampledImageArrayDynamicIndexing)
            REND_HAS_FEATURE(SHADER_STORAGE_BUFFER_ARRAY_DYNAMIC_INDEXING, shaderStorageBufferArrayDynamicIndexing)
            REND_HAS_FEATURE(SHADER_STORAGE_IMAGE_ARRAY_DYNAMIC_INDEXING, shaderStorageImageArrayDynamicIndexing)
            REND_HAS_FEATURE(SHADER_CLIP_DISTANCE, shaderClipDistance)
            REND_HAS_FEATURE(SHADER_CULL_DISTANCE, shaderCullDistance)
            REND_HAS_FEATURE(SHADER_FLOAT64, shaderFloat64)
            REND_HAS_FEATURE(SHADER_INT64, shaderInt64)
            REND_HAS_FEATURE(SHADER_INT16, shaderInt16)
            REND_HAS_FEATURE(SHADER_RESOURCE_RESIDENCY, shaderResourceResidency)
            REND_HAS_FEATURE(SHADER_RESOURCE_MIN_LOD, shaderResourceMinLod)
            REND_HAS_FEATURE(SPARSE_BINDING, sparseBinding)
            REND_HAS_FEATURE(SPARSE_RESIDENCY_BUFFER, sparseResidencyBuffer)
            REND_HAS_FEATURE(SPARSE_RESIDENCY_IMAGE2_D, sparseResidencyImage2D)
            REND_HAS_FEATURE(SPARSE_RESIDENCY_IMAGE3_D, sparseResidencyImage3D)
            REND_HAS_FEATURE(SPARSE_RESIDENCY2_SAMPLES, sparseResidency2Samples)
            REND_HAS_FEATURE(SPARSE_RESIDENCY4_SAMPLES, sparseResidency4Samples)
            REND_HAS_FEATURE(SPARSE_RESIDENCY8_SAMPLES, sparseResidency8Samples)
            REND_HAS_FEATURE(SPARSE_RESIDENCY16_SAMPLES, sparseResidency16Samples)
            REND_HAS_FEATURE(SPARSE_RESIDENCY_ALIASED, sparseResidencyAliased)
            REND_HAS_FEATURE(VARIABLE_MULTISAMPLE_RATE, variableMultisampleRate)
            REND_HAS_FEATURE(INHERITED_QUERIES, inheritedQueries)
            default: return false;
        }
    }

    bool has_vk_1_1_feature(const VkPhysicalDeviceVulkan11Features& have, DeviceFeature want)
    {
        switch (want)
        {
            REND_HAS_FEATURE(STORAGE_BUFFER_16_BIT_ACCESS, storageBuffer16BitAccess)
            REND_HAS_FEATURE(UNIFORM_AND_STORAGE_BUFFER_16_BIT_ACCESS, uniformAndStorageBuffer16BitAccess)
            REND_HAS_FEATURE(STORAGE_PUSH_CONSTANT_16, storagePushConstant16)
            REND_HAS_FEATURE(STORAGE_INPUT_OUTPUT_16, storageInputOutput16)
            REND_HAS_FEATURE(MULTIVIEW, multiview)
            REND_HAS_FEATURE(MULTIVIEW_GEOMETRY_SHADER, multiviewGeometryShader)
            REND_HAS_FEATURE(MULTIVIEW_TESSELLATION_SHADER, multiviewTessellationShader)
            REND_HAS_FEATURE(VARIABLE_POINTERS_STORAGE_BUFFER, variablePointersStorageBuffer)
            REND_HAS_FEATURE(VARIABLE_POINTERS, variablePointers)
            REND_HAS_FEATURE(PROTECTED_MEMORY, protectedMemory)
            REND_HAS_FEATURE(SAMPLER_YCBCR_CONVERSION, samplerYcbcrConversion)
            REND_HAS_FEATURE(SHADER_DRAW_PARAMETERS, shaderDrawParameters)
            default: return false;
        }
    }

    bool has_vk_1_2_feature(const VkPhysicalDeviceVulkan12Features& have, DeviceFeature want)
    {
        switch(want)
        {
            REND_HAS_FEATURE(SAMPLER_MIRROR_CLAMP_TO_EDGE, samplerMirrorClampToEdge)
            REND_HAS_FEATURE(DRAW_INDIRECT_COUNT, drawIndirectCount)
            REND_HAS_FEATURE(STORAGE_BUFFER8_BIT_ACCESS, storageBuffer8BitAccess)
            REND_HAS_FEATURE(UNIFORM_AND_STORAGE_BUFFER8_BIT_ACCESS, uniformAndStorageBuffer8BitAccess)
            REND_HAS_FEATURE(STORAGE_PUSH_CONSTANT8, storagePushConstant8)
            REND_HAS_FEATURE(SHADER_BUFFER_INT64_ATOMICS, shaderBufferInt64Atomics)
            REND_HAS_FEATURE(SHADER_SHARED_INT64_ATOMICS, shaderSharedInt64Atomics)
            REND_HAS_FEATURE(SHADER_FLOAT16, shaderFloat16)
            REND_HAS_FEATURE(SHADER_INT8, shaderInt8)
            REND_HAS_FEATURE(DESCRIPTOR_INDEXING, descriptorIndexing)
            REND_HAS_FEATURE(SHADER_INPUT_ATTACHMENT_ARRAY_DYNAMIC_INDEXING, shaderInputAttachmentArrayDynamicIndexing)
            REND_HAS_FEATURE(SHADER_UNIFORM_TEXEL_BUFFER_ARRAY_DYNAMIC_INDEXING, shaderUniformTexelBufferArrayDynamicIndexing)
            REND_HAS_FEATURE(SHADER_STORAGE_TEXEL_BUFFER_ARRAY_DYNAMIC_INDEXING, shaderStorageTexelBufferArrayDynamicIndexing)
            REND_HAS_FEATURE(SHADER_UNIFORM_BUFFER_ARRAY_NON_UNIFORM_INDEXING, shaderUniformBufferArrayNonUniformIndexing)
            REND_HAS_FEATURE(SHADER_SAMPLED_IMAGE_ARRAY_NON_UNIFORM_INDEXING, shaderSampledImageArrayNonUniformIndexing)
            REND_HAS_FEATURE(SHADER_STORAGE_BUFFER_ARRAY_NON_UNIFORM_INDEXING, shaderStorageBufferArrayNonUniformIndexing)
            REND_HAS_FEATURE(SHADER_STORAGE_IMAGE_ARRAY_NON_UNIFORM_INDEXING, shaderStorageImageArrayNonUniformIndexing)
            REND_HAS_FEATURE(SHADER_INPUT_ATTACHMENT_ARRAY_NON_UNIFORM_INDEXING, shaderInputAttachmentArrayNonUniformIndexing)
            REND_HAS_FEATURE(SHADER_UNIFORM_TEXEL_BUFFER_ARRAY_NON_UNIFORM_INDEXING, shaderUniformTexelBufferArrayNonUniformIndexing)
            REND_HAS_FEATURE(SHADER_STORAGE_TEXEL_BUFFER_ARRAY_NON_UNIFORM_INDEXING, shaderStorageTexelBufferArrayNonUniformIndexing)
            REND_HAS_FEATURE(DESCRIPTOR_BINDING_UNIFORM_BUFFER_UPDATE_AFTER_BIND, descriptorBindingUniformBufferUpdateAfterBind)
            REND_HAS_FEATURE(DESCRIPTOR_BINDING_SAMPLED_IMAGE_UPDATE_AFTER_BIND, descriptorBindingSampledImageUpdateAfterBind)
            REND_HAS_FEATURE(DESCRIPTOR_BINDING_STORAGE_IMAGE_UPDATE_AFTER_BIND, descriptorBindingStorageImageUpdateAfterBind)
            REND_HAS_FEATURE(DESCRIPTOR_BINDING_STORAGE_BUFFER_UPDATE_AFTER_BIND, descriptorBindingStorageBufferUpdateAfterBind)
            REND_HAS_FEATURE(DESCRIPTOR_BINDING_UNIFORM_TEXEL_BUFFER_UPDATE_AFTER_BIND, descriptorBindingUniformTexelBufferUpdateAfterBind)
            REND_HAS_FEATURE(DESCRIPTOR_BINDING_STORAGE_TEXEL_BUFFER_UPDATE_AFTER_BIND, descriptorBindingStorageTexelBufferUpdateAfterBind)
            REND_HAS_FEATURE(DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING, descriptorBindingUpdateUnusedWhilePending)
            REND_HAS_FEATURE(DESCRIPTOR_BINDING_PARTIALLY_BOUND, descriptorBindingPartiallyBound)
            REND_HAS_FEATURE(DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT, descriptorBindingVariableDescriptorCount)
            REND_HAS_FEATURE(RUNTIME_DESCRIPTOR_ARRAY, runtimeDescriptorArray)
            REND_HAS_FEATURE(SAMPLER_FILTER_MINMAX, samplerFilterMinmax)
            REND_HAS_FEATURE(SCALAR_BLOCK_LAYOUT, scalarBlockLayout)
            REND_HAS_FEATURE(IMAGELESS_FRAMEBUFFER, imagelessFramebuffer)
            REND_HAS_FEATURE(UNIFORM_BUFFER_STANDARD_LAYOUT, uniformBufferStandardLayout)
            REND_HAS_FEATURE(SHADER_SUBGROUP_EXTENDED_TYPES, shaderSubgroupExtendedTypes)
            REND_HAS_FEATURE(SEPARATE_DEPTH_STENCIL_LAYOUTS, separateDepthStencilLayouts)
            REND_HAS_FEATURE(HOST_QUERY_RESET, hostQueryReset)
            REND_HAS_FEATURE(TIMELINE_SEMAPHORE, timelineSemaphore)
            REND_HAS_FEATURE(BUFFER_DEVICE_ADDRESS, bufferDeviceAddress)
            REND_HAS_FEATURE(BUFFER_DEVICE_ADDRESS_CAPTURE_REPLAY, bufferDeviceAddressCaptureReplay)
            REND_HAS_FEATURE(BUFFER_DEVICE_ADDRESS_MULTI_DEVICE, bufferDeviceAddressMultiDevice)
            REND_HAS_FEATURE(VULKAN_MEMORY_MODEL, vulkanMemoryModel)
            REND_HAS_FEATURE(VULKAN_MEMORY_MODEL_DEVICE_SCOPE, vulkanMemoryModelDeviceScope)
            REND_HAS_FEATURE(VULKAN_MEMORY_MODEL_AVAILABILITY_VISIBILITY_CHAINS, vulkanMemoryModelAvailabilityVisibilityChains)
            REND_HAS_FEATURE(SHADER_OUTPUT_VIEWPORT_INDEX, shaderOutputViewportIndex)
            REND_HAS_FEATURE(SHADER_OUTPUT_LAYER, shaderOutputLayer)
            REND_HAS_FEATURE(SUBGROUP_BROADCAST_DYNAMIC_ID, subgroupBroadcastDynamicId)
            default: return false;
        }
    }

    bool has_vk_1_3_feature(const VkPhysicalDeviceVulkan13Features& have, DeviceFeature want)
    {
        switch(want)
        {
            REND_HAS_FEATURE(ROBUST_IMAGE_ACCESS, robustImageAccess)
            REND_HAS_FEATURE(INLINE_UNIFORM_BLOCK, inlineUniformBlock)
            REND_HAS_FEATURE(DESCRIPTOR_BINDING_INLINE_UNIFORM_BLOCK_UPDATE_AFTER_BIND, descriptorBindingInlineUniformBlockUpdateAfterBind)
            REND_HAS_FEATURE(PIPELINE_CREATION_CACHE_CONTROL, pipelineCreationCacheControl)
            REND_HAS_FEATURE(PRIVATE_DATA, privateData)
            REND_HAS_FEATURE(SHADER_DEMOTE_TO_HELPER_INVOCATION, shaderDemoteToHelperInvocation)
            REND_HAS_FEATURE(SHADER_TERMINATE_INVOCATION, shaderTerminateInvocation)
            REND_HAS_FEATURE(SUBGROUP_SIZE_CONTROL, subgroupSizeControl)
            REND_HAS_FEATURE(COMPUTE_FULL_SUBGROUPS, computeFullSubgroups)
            REND_HAS_FEATURE(SYNCHRONIZATION2, synchronization2)
            REND_HAS_FEATURE(TEXTURE_COMPRESSION_ASTC_HDR, textureCompressionASTC_HDR)
            REND_HAS_FEATURE(SHADER_ZERO_INITIALIZE_WORKGROUP_MEMORY, shaderZeroInitializeWorkgroupMemory)
            REND_HAS_FEATURE(DYNAMIC_RENDERING, dynamicRendering)
            REND_HAS_FEATURE(SHADER_INTEGER_DOT_PRODUCT, shaderIntegerDotProduct)
            REND_HAS_FEATURE(MAINTENANCE4, maintenance4)
            default: return false;
        }
    }

#undef REND_HAS_FEATURE
}

bool PhysicalDeviceFeatures::has_feature(DeviceFeature want) const
{
    if (want >= DeviceFeature::VK_1_0_FEATURES_START && want < DeviceFeature::VK_1_0_FEATURES_END)
    {
        return ::has_vk_1_0_feature(vk_1_0_features, want);
    }

    if (want >= DeviceFeature::VK_1_1_FEATURES_START && want < DeviceFeature::VK_1_1_FEATURES_END)
    {
        return ::has_vk_1_1_feature(vk_1_1_features, want);
    }

    if (want >= DeviceFeature::VK_1_2_FEATURES_START && want < DeviceFeature::VK_1_2_FEATURES_END)
    {
        return ::has_vk_1_2_feature(vk_1_2_features, want);
    }

    if (want >= DeviceFeature::VK_1_3_FEATURES_START && want < DeviceFeature::VK_1_3_FEATURES_END)
    {
        return ::has_vk_1_3_feature(vk_1_3_features, want);
    }

    return false;
}

bool PhysicalDeviceFeatures::has_features(const std::vector<DeviceFeature>& want) const
{
    return std::ranges::all_of(want, [&](auto feature)
    {
        return has_feature(feature);
    });
}
