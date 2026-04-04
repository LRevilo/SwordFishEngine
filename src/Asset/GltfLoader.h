#pragma once 
#include "GeometryTypes.h"
#include "AssetTypes.h"
#include "AssetCommands.h"
#include "HierarchyManager.h"
#include "TRSManager.h"
#include "MaterialManager.h"
#include <fastgltf/core.hpp>
#include <fastgltf/types.hpp>
#include <filesystem>
#include <optional>
#include <memory>

namespace Renderer {
    struct DeviceContext;
    struct UploadContext;
    struct RenderContext;
}

struct SceneContext;  




namespace GltfLoader
{   
    std::optional<fastgltf::Asset> ParseGltf  (const std::filesystem::path& path);
    Mesh   LoadMesh     (const fastgltf::Asset& asset, const fastgltf::Mesh& gltfMesh);   
    
    void LoadGeometry(Renderer::UploadContext& uploadCtx, Renderer::DeviceContext& devCtx,
                  Renderer::RenderContext& renderCtx,
                  const fastgltf::Asset& asset, std::shared_ptr<PendingAsset>& pending,
                  std::vector<VertexType>& outVertexTypes);   
    
    void LoadTextures (Renderer::UploadContext& uploadCtx, Renderer::DeviceContext& devCtx ,
                     const fastgltf::Asset& asset, std::shared_ptr<PendingAsset>& pending); 
    
    void LoadMaterials(const fastgltf::Asset& asset, std::shared_ptr<PendingAsset>& pending);  
    
    void LoadHierarchy(        
        const fastgltf::Asset& asset, 
        std::shared_ptr<PendingAsset>& pending, 
        const std::vector<VertexType>& meshVertexTypes, 
        std::unordered_map<uint32_t, uint32_t>& outGltfToLocal); 


    
    void LoadSkins(
        Renderer::UploadContext& uploadCtx, 
        Renderer::DeviceContext& devCtx,   
        const fastgltf::Asset& asset, std::shared_ptr<PendingAsset>& pending,
        const std::unordered_map<uint32_t, uint32_t>& gltfToLocal);
    
    void   ProcessLoad  (Renderer::UploadContext& uploadCtx, Renderer::DeviceContext& devCtx, Renderer::RenderContext& renderCtx, SceneContext& sceneCtx, AssetCommands::Load& cmd);
    
    void   Inspect      (const std::filesystem::path& path);    

}