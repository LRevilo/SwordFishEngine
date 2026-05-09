#pragma once 
#include "SF/Geometry/GeometryTypes.h"
#include "SF/Asset/AssetTypes.h"
#include "SF/Asset/AssetCommands.h"
#include "SF/Managers/HierarchyManager.h"
//#include "SF/Managers/TRSManager.h"
#include "SF/Maths/TRS.h"
#include "SF/Managers/MaterialManager.h"
#include <fastgltf/core.hpp>
#include <fastgltf/types.hpp>
#include <filesystem>
#include <optional>
#include <memory>

#include "ImageDecoder.h"

namespace SF {

namespace Renderer {
    struct DeviceContext;
    struct UploadContext;
    struct RenderContext;
}

struct SceneContext;  




namespace GltfLoader
{   
    std::optional<fastgltf::Asset> ParseGltf  (const std::filesystem::path& path);
    Mesh LoadPrimitive(
        const fastgltf::Asset& asset, 
        const fastgltf::Primitive& primitive, 
        const std::string& name);   
    
    void LoadGeometry(
        const fastgltf::Asset& asset,
        std::vector<Mesh>& outMeshes,
        std::vector<Primitive>& outPrimitives,
        std::vector<BoundingSphere>& outBoundingSpheres,
        std::vector<std::vector<uint32_t>>& outMeshPrimitiveSlots,
        std::optional<Maths::Mat3> correction);
    
    void LoadTextures(
        const fastgltf::Asset& asset,
        std::vector<DecodedImage>& outImages,
        std::vector<VkFormat>& outFormats); 
    
    void LoadMaterials(
        const fastgltf::Asset& asset, 
        std::vector<Material>& outMaterials);  
    
    void LoadHierarchy(
        const fastgltf::Asset& asset,
        std::vector<HierarchyNode>& outNodes,
        std::vector<TRS>& outTRS,
        std::vector<SkinJoint>& outSkinJoints,
        const std::vector<std::vector<uint32_t>>& meshPrimitiveSlots,
        std::unordered_map<uint32_t, uint32_t>& outGltfToLocal,
        std::optional<TRS> transformCorrection);

    void LoadAnimations(
        const fastgltf::Asset& asset,
        std::vector<AnimationClip>& outClips,
        const std::unordered_map<uint32_t, uint32_t>& gltfToLocal);
    
    void LoadSkins(
        const fastgltf::Asset& asset,
        std::vector<std::vector<uint32_t>>& outSkinJointOffsets,
        const std::unordered_map<uint32_t, uint32_t>& gltfToLocal,
        const std::unordered_map<uint32_t, uint32_t>& skinToMeshNode);
    
    void   ProcessLoad  (Renderer::UploadContext& uploadCtx, Renderer::DeviceContext& devCtx, Renderer::RenderContext& renderCtx, SceneContext& sceneCtx, AssetCommands::Load& cmd);
    
    void   Inspect      (const std::filesystem::path& path);    

}

} // namespace SF
