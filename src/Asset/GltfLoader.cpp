#include "GltfLoader.h"
#include "RenderUtils.h" 
#include "UploadContext.h"
#include "DeviceContext.h" 
#include "RenderContext.h"
#include "SceneContext.h"   

#include "GeometryTypes.h"
#include "MaterialTypes.h"

#include <unordered_set>
#include <queue>

#include <fastgltf/core.hpp>
#include <fastgltf/types.hpp>
#include <fastgltf/tools.hpp>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/matrix_decompose.hpp>

#include "ImageDecoder.h"


#include <future>   
#include "Timer.h"
#include "Log.h"

namespace GltfLoader
{   
    std::optional<fastgltf::Asset> ParseGltf(const std::filesystem::path& path)
    {
        static fastgltf::Parser parser;
        auto data = fastgltf::GltfDataBuffer::FromPath(path);
        if (data.error() != fastgltf::Error::None)
        {
            LOG_ERROR("[GltfLoader] Failed to load file: {}", fastgltf::getErrorMessage(data.error()));
            return std::nullopt;
        }
    
        auto ext = path.extension();
        auto asset = (ext == ".glb")
            ? parser.loadGltfBinary(data.get(), path.parent_path(), fastgltf::Options::DecomposeNodeMatrices)

            : parser.loadGltf(data.get(), path.parent_path(), 
             fastgltf::Options::DecomposeNodeMatrices 
            | fastgltf::Options::LoadExternalBuffers
            | fastgltf::Options::LoadExternalImages
            );
    
        if (asset.error() != fastgltf::Error::None)
        {
            LOG_ERROR("[GltfLoader] Failed to parse glTF: {}", fastgltf::getErrorMessage(asset.error()));
            return std::nullopt;
        }
        return std::move(asset.get());
    }

    VertexLayout DetectLayout(const fastgltf::Primitive& primitive)
    {
    VertexLayout present = (VertexLayout)0;

        auto Check = [&](const char* name, VertexLayout flag)
        {
            if (primitive.findAttribute(name) != primitive.attributes.end())
                present = (VertexLayout)((uint32_t)present | (uint32_t)flag);
        };

        Check("POSITION",   VertexLayout::Position);
        Check("NORMAL",     VertexLayout::Normal);
        Check("TANGENT",    VertexLayout::Tangent);
        Check("TEXCOORD_0", VertexLayout::UV0);
        Check("TEXCOORD_1", VertexLayout::UV1);
        Check("JOINTS_0",   VertexLayout::Joints);
        Check("WEIGHTS_0",  VertexLayout::Weights);

        if (((uint32_t)present & (uint32_t)VertexLayout::Full) == (uint32_t)VertexLayout::Full)
            return VertexLayout::Full;  

        // always same vertex layout for now    
        return VertexLayout::Full;

        return VertexLayout::Simple;
    }


    Mesh LoadMesh(const fastgltf::Asset& asset, const fastgltf::Mesh& gltfMesh)
    {
        Mesh result;
        result.name     = gltfMesh.name;
        auto& primitive = gltfMesh.primitives[0];
    
        // Load indices
        if (primitive.indicesAccessor.has_value())
        {
            auto& accessor = asset.accessors[primitive.indicesAccessor.value()];
            result.Indices.resize(accessor.count);
            fastgltf::iterateAccessorWithIndex<uint32_t>(asset, accessor, [&](uint32_t index, size_t i)
            { result.Indices[i] = index; });
        }
    
        // Load raw attributes
        std::vector<glm::vec3>  positions, normals;
        std::vector<glm::vec4>  tangents, weights;
        std::vector<glm::vec2>  uv0, uv1;
        std::vector<glm::uvec4> joints;
    
        auto LoadVec3 = [&](const char* name, std::vector<glm::vec3>& out)
        {
            auto it = primitive.findAttribute(name);
            if (it == primitive.attributes.end()) return;
            auto& accessor = asset.accessors[it->accessorIndex];
            out.resize(accessor.count);
            fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(asset, accessor, [&](fastgltf::math::fvec3 v, size_t i)
            { out[i] = { v.x(), v.y(), v.z() }; });
        };

        auto LoadVec2 = [&](const char* name, std::vector<glm::vec2>& out)
        {
            auto it = primitive.findAttribute(name);
            if (it == primitive.attributes.end()) return;
            auto& accessor = asset.accessors[it->accessorIndex];
            out.resize(accessor.count);
            fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec2>(asset, accessor, [&](fastgltf::math::fvec2 v, size_t i)
            { out[i] = { v.x(), v.y() }; });
        };

        auto LoadVec4 = [&](const char* name, std::vector<glm::vec4>& out)
        {
            auto it = primitive.findAttribute(name);
            if (it == primitive.attributes.end()) return;
            auto& accessor = asset.accessors[it->accessorIndex];
            out.resize(accessor.count);
            fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec4>(asset, accessor, [&](fastgltf::math::fvec4 v, size_t i)
            { out[i] = { v.x(), v.y(), v.z(), v.w() }; });
        };

        auto LoadUVec4 = [&](const char* name, std::vector<glm::uvec4>& out)
        {
            auto it = primitive.findAttribute(name);
            if (it == primitive.attributes.end()) return;
            auto& accessor = asset.accessors[it->accessorIndex];
            out.resize(accessor.count);
            fastgltf::iterateAccessorWithIndex<fastgltf::math::uvec4>(asset, accessor, [&](fastgltf::math::uvec4 v, size_t i)
            { out[i] = { v.x(), v.y(), v.z(), v.w() }; });
        };
    
        LoadVec3 ("POSITION",   positions);
        LoadVec3 ("NORMAL",     normals);
        LoadVec4 ("TANGENT",    tangents);
        LoadVec2 ("TEXCOORD_0", uv0);
        LoadVec2 ("TEXCOORD_1", uv1);
        LoadVec4 ("WEIGHTS_0",  weights);
        LoadUVec4("JOINTS_0",   joints);
    
        VertexLayout layout    = DetectLayout(primitive);
        size_t       vertCount = positions.size();
    
        if (layout == VertexLayout::Full)
        {
            auto& verts = result.Vertices.Data.emplace<std::vector<VertexFull>>(vertCount);
            for (size_t i = 0; i < vertCount; i++)
            {
                verts[i].position = positions[i];
                verts[i].normal   = normals.empty()   ? glm::vec3(0) : normals[i];
                verts[i].tangent  = tangents.empty()  ? glm::vec4(0) : tangents[i];
                verts[i].uv0      = uv0.empty()       ? glm::vec2(0) : uv0[i];
                verts[i].uv1      = uv1.empty()       ? glm::vec2(0) : uv1[i];
                verts[i].joints   = joints.empty()    ? glm::uvec4(0): joints[i];
                verts[i].weights  = weights.empty()   ? glm::vec4(0) : weights[i];
            }
        }
        else
        {
            auto& verts = result.Vertices.Data.emplace<std::vector<VertexSimple>>(vertCount);
            for (size_t i = 0; i < vertCount; i++)
            {
                verts[i].position = positions[i];
                verts[i].normal   = normals.empty() ? glm::vec3(0) : normals[i];
                verts[i].uv0      = uv0.empty()     ? glm::vec2(0) : uv0[i];
            }
        }
    
        LOG("[GltfLoader] Loaded '{}' - {} vertices, {} indices, layout: {}",
            result.name, result.Vertices.Size(), result.Indices.size(),
            layout == VertexLayout::Full ? "Full" : "Simple");
    
        return result;
    }


   MaterialType DetectMaterialType(const fastgltf::Material& gltfMat)
    {
        bool hasNormal    = gltfMat.normalTexture.has_value();
        bool hasRoughness = gltfMat.pbrData.metallicRoughnessTexture.has_value();

        if (hasNormal && hasRoughness) return MaterialType::PBR;
        if (gltfMat.pbrData.baseColorTexture.has_value()) return MaterialType::Texture;
        return MaterialType::Unlit;
    }

    MaterialData BuildMaterial(const fastgltf::Material& gltfMat, MaterialType type, const PendingAsset& pending)
    {
        glm::vec4 baseColor = {
            gltfMat.pbrData.baseColorFactor[0],
            gltfMat.pbrData.baseColorFactor[1],
            gltfMat.pbrData.baseColorFactor[2],
            gltfMat.pbrData.baseColorFactor[3]
        };

        switch (type)
        {
            case MaterialType::PBR:
            {
                PBRMaterialData mat;
                mat.BaseColor = baseColor;
                mat.Roughness = gltfMat.pbrData.roughnessFactor;
                mat.Metallic  = gltfMat.pbrData.metallicFactor;
                if (gltfMat.pbrData.baseColorTexture.has_value())
                    mat.AlbedoTextureID     = pending.Info.TextureSpan.Start + gltfMat.pbrData.baseColorTexture->textureIndex;
                if (gltfMat.normalTexture.has_value())
                    mat.NormalTextureID     = pending.Info.TextureSpan.Start + gltfMat.normalTexture->textureIndex;
                if (gltfMat.pbrData.metallicRoughnessTexture.has_value())
                    mat.RoughnessTextureID  = pending.Info.TextureSpan.Start + gltfMat.pbrData.metallicRoughnessTexture->textureIndex;
                return mat;
            }
            case MaterialType::Texture:
            {
                TextureMaterialData mat;
                mat.BaseColor   = baseColor;
                if (gltfMat.pbrData.baseColorTexture.has_value())
                    mat.AlbedoTextureID = pending.Info.TextureSpan.Start + gltfMat.pbrData.baseColorTexture->textureIndex;
                return mat;
            }
            default:
            {
                UnlitMaterialData mat;
                mat.BaseColor = baseColor;
                return mat;
            }
        }
    }




    //  Load geometry, upload to GPU, fill pending resources 
    void LoadGeometry(
        Renderer::UploadContext& uploadCtx, 
        Renderer::DeviceContext& devCtx,
        Renderer::RenderContext& renderCtx,
        const fastgltf::Asset& asset, 
        std::shared_ptr<PendingAsset>& pending,
        std::vector<VertexLayout>& outLayouts)
    {   
        LOG("LoadGeometry start");
        for (auto& gltfMesh : asset.meshes)
        {
            Mesh cpuMesh = LoadMesh(asset, gltfMesh);
            if (cpuMesh.Vertices.Size() == 0) {
                LOG_ERROR("[GltfLoader] Empty mesh '{}' skipped", cpuMesh.name);
                continue;
            }
            outLayouts.push_back(cpuMesh.Vertices.Layout); 
            pending->Resources.BoundingSpheres.push_back(ComputeBoundingSphere(cpuMesh));
            pending->Resources.Geometry.push_back(Renderer::Upload::UploadMesh(uploadCtx, devCtx, renderCtx, cpuMesh));
        }
        LOG("LoadGeometry end");
    }



    void LoadTextures(
        Renderer::UploadContext& uploadCtx, 
        Renderer::DeviceContext& devCtx,
        const fastgltf::Asset& asset, 
        std::shared_ptr<PendingAsset>& pending)
    {  
        LOG("LoadTextures start");
        auto asset_path = pending->Info.Path.string();  

        std::vector<DecodedImage>        decoded(asset.textures.size());
        std::vector<std::future<void>>   futures;  

        uint64_t tDecodeStart = Timer::GetGlobalTicksNS();

        for (size_t i = 0; i < asset.textures.size(); i++)
            futures.push_back(std::async(std::launch::async, [&, i]() {
                Log::SetThreadName("Decode_" + std::to_string(i));
                decoded[i] = DecodeImage(asset, i);
            }));

        for (auto& f : futures) f.get();
        LOG("[Timing] DecodeTextures {}: {:.2f}ms", asset_path ,(Timer::GetGlobalTicksNS() - tDecodeStart) / 1e6);

        uint64_t tUploadStart = Timer::GetGlobalTicksNS();
        for (auto& img : decoded)
        {
            if (!img.Data) continue;
            pending->Resources.Textures.push_back(
                Renderer::Upload::UploadTexture(uploadCtx, devCtx, img.Data, img.Width, img.Height, VK_FORMAT_R8G8B8A8_SRGB));
            free(img.Data);
        } 
     
        LOG("[Timing] UploadTextures {}: {:.2f}ms", asset_path ,(Timer::GetGlobalTicksNS() - tUploadStart) / 1e6);

        LOG("LoadTextures end");
    }




    //  Load materials, remap texture IDs, fill pending resources 
    void LoadMaterials(
        const fastgltf::Asset& asset, 
        std::shared_ptr<PendingAsset>& pending)
    {   
        LOG("LoadMaterials start");

        for (auto& gltfMat : asset.materials)
        {
            //MaterialType    type    = DetectMaterialType(gltfMat); 
            MaterialType type = MaterialType::PBR;
            MaterialData materialData = BuildMaterial(gltfMat, type, *pending);
            pending->Resources.Materials.push_back(materialData);
        }
     
        LOG("LoadMaterials end");
    }

    //  Load hierarchy, breadth first, remap all IDs 
    void LoadHierarchy(
        const fastgltf::Asset& asset, 
        std::shared_ptr<PendingAsset>& pending, 
        const std::vector<VertexLayout>& meshLayouts, 
        std::unordered_map<uint32_t, uint32_t>& outGltfToLocal)
    {   
        LOG("LoadHierarchy start"); 
        LOG("Total gltf nodes: {}", asset.nodes.size());
        // Build bone set - any node referenced by a skin joint list is a bone
        std::unordered_set<uint32_t> boneSet;
        for (auto& skin : asset.skins)
            for (auto joint : skin.joints)
                boneSet.insert(joint);

        // Find root nodes - any node not referenced as a child
        std::unordered_set<uint32_t> hasParent;
        for (auto& node : asset.nodes)
            for (auto child : node.children)
                hasParent.insert(child);

        // Maps gltf node index -> our breadth first local index
        // Needed later to remap skin joint indices to our hierarchy order
        std::unordered_map<uint32_t, uint32_t> gltfToLocal;

        // Queue holds: gltf node index, local parent index
        std::queue<std::pair<uint32_t, uint32_t>> queue;
        for (uint32_t i = 0; i < asset.nodes.size(); i++)
            if (!hasParent.contains(i))
                queue.push({ i, INVALID_ID }); 

        LOG("Root nodes found: {}", queue.size()); 


        uint32_t nextLocalIndex = 0;

        while (!queue.empty())
        {
            auto [gltfIndex, parentLocalIndex] = queue.front();
            queue.pop();

            auto&    gltfNode = asset.nodes[gltfIndex];
            uint32_t myLocal  = nextLocalIndex++;

            // Record the mapping from gltf node index to our local breadth first index
            // We need this because skin joints reference gltf node indices, not our indices
            gltfToLocal[gltfIndex] = myLocal;

            // TRSNode 
            // Fallback incase gltf options aren't passed in to always return trs
            TRSNode trs;
            std::visit([&](auto& transform)
            {
                using T = std::decay_t<decltype(transform)>;
                if constexpr (std::is_same_v<T, fastgltf::TRS>)
                {
                    trs.Translation = { transform.translation[0], transform.translation[1], transform.translation[2] };
                    trs.Rotation    = { transform.rotation[3], transform.rotation[0], transform.rotation[1], transform.rotation[2] };
                    trs.Scale       = { transform.scale[0], transform.scale[1], transform.scale[2] };
                }
                else if constexpr (std::is_same_v<T, fastgltf::math::fmat4x4>)
                {
                    glm::mat4 matrix;
                    memcpy(&matrix, &transform, sizeof(glm::mat4));
                    glm::vec3 skew;
                    glm::vec4 perspective;
                    glm::decompose(matrix, trs.Scale, trs.Rotation, trs.Translation, skew, perspective);
                }
            }, gltfNode.transform);     



            pending->Resources.TRSNodes.push_back(trs);

            // HierarchyNode 
            HierarchyNode node;

            // Remap local indices to manager indices using span starts
            node.Index       = pending->Info.HierarchySpan.Start + myLocal;
            node.ParentIndex = parentLocalIndex == INVALID_ID
                             ? INVALID_ID
                             : pending->Info.HierarchySpan.Start + parentLocalIndex;
            node.Name        = gltfNode.name;
            node.IsBone      = boneSet.contains(gltfIndex);

            // Remap geometry index
            if (gltfNode.meshIndex.has_value()) {  
                uint32_t meshIdx      = gltfNode.meshIndex.value();
                node.GeometryID       = pending->Info.GeometrySpan.Start + meshIdx;
                node.BoundingSphereID = pending->Info.BoundingSphereSpan.Start + meshIdx;
                node.Layout           = meshLayouts[meshIdx];
            }

            if (gltfNode.skinIndex.has_value())
                node.SkinIndex = gltfNode.skinIndex.value();

            // Remap material index from first primitive
            if (gltfNode.meshIndex.has_value())
            {
                auto& gltfMesh = asset.meshes[gltfNode.meshIndex.value()];
                if (!gltfMesh.primitives.empty() && gltfMesh.primitives[0].materialIndex.has_value())
                    node.MaterialID = pending->Info.MaterialSpan.Start + gltfMesh.primitives[0].materialIndex.value();
            }

            // Children will occupy the next N slots after all currently queued nodes
            uint32_t childCount = static_cast<uint32_t>(gltfNode.children.size());
            if (childCount > 0)
            {
                uint32_t childrenLocalStart = nextLocalIndex + static_cast<uint32_t>(queue.size());
                node.Children = { pending->Info.HierarchySpan.Start + childrenLocalStart, childCount };
                for (uint32_t childIdx : gltfNode.children)
                    queue.push({ childIdx, myLocal });
            }

            pending->Resources.HierarchyNodes.push_back(node);
        }
        LOG("Total nodes processed: {}", nextLocalIndex);

        // Fill skin joints in skin joint list order.
        // Each skin defines an ordered list of joint node indices — this order matches
        // the bone indices stored in vertex data (JOINTS_0). So InstanceBones[i] must
        // contain the transform of the joint at skin.joints[i].
        // We remap gltf node indices to our hierarchy indices using gltfToLocal.
        for (uint32_t skinIdx = 0; skinIdx < asset.skins.size(); skinIdx++)
        {
            auto& skin = asset.skins[skinIdx];
            if (skin.inverseBindMatrices.has_value())
            {
                auto& accessor = asset.accessors[skin.inverseBindMatrices.value()];
                fastgltf::iterateAccessorWithIndex<fastgltf::math::fmat4x4>(asset, accessor,
                    [&](fastgltf::math::fmat4x4 mat, std::size_t i)
                    {
                        SkinJoint sj;
                        sj.SkinIndex  = skinIdx;
                        sj.LocalIndex = gltfToLocal[skin.joints[i]];
                        memcpy(&sj.InverseBindMatrix, &mat, sizeof(glm::mat4));
                        pending->Resources.SkinJoints.push_back(sj);
                    });
            }
            else
            {
                for (uint32_t i = 0; i < skin.joints.size(); i++)
                {
                    SkinJoint sj;
                    sj.SkinIndex         = skinIdx;
                    sj.LocalIndex        = gltfToLocal[skin.joints[i]];
                    sj.InverseBindMatrix = glm::mat4(1.0f);
                    pending->Resources.SkinJoints.push_back(sj);
                }
            }
        }
        // output the local node map
        outGltfToLocal = gltfToLocal;
        LOG("LoadHierarchy end"); 
    }

    void LoadSkins(Renderer::UploadContext& uploadCtx, Renderer::DeviceContext& devCtx,
                   const fastgltf::Asset& asset, std::shared_ptr<PendingAsset>& pending,
                   const std::unordered_map<uint32_t, uint32_t>& gltfToLocal)
    {   
        LOG("LoadSkins start");
        for (auto& skin : asset.skins)
        {
            if (skin.joints.empty())
            {
                pending->Resources.Skins.push_back({});
                continue;
            }
    
            // Build local joint offsets in skin joint list order
            std::vector<uint32_t> jointOffsets;
            jointOffsets.reserve(skin.joints.size());
            for (auto joint : skin.joints)
                jointOffsets.push_back(gltfToLocal.at(joint));
    
            pending->Resources.Skins.push_back(
                Renderer::Upload::UploadSkin(uploadCtx, devCtx, jointOffsets));
        }
        LOG("LoadSkins end");
    }


    void ProcessLoad(Renderer::UploadContext& uploadCtx, Renderer::DeviceContext& devCtx,
                     Renderer::RenderContext& renderCtx, SceneContext& sceneCtx,
                     AssetCommands::Load& cmd)
    {
        auto& pending = cmd.Pending;

        // Parse the file 
        uint64_t tParseStart = Timer::GetGlobalTicksNS();
        auto asset = ParseGltf(pending->Info.Path);
        uint64_t tParseEnd = Timer::GetGlobalTicksNS();


        if (!asset) {
            LOG_ERROR("[Upload] Failed to parse asset: {}", pending->Info.Path.string());
            return;
        }

        uint32_t meshCount         = static_cast<uint32_t>(asset->meshes.size());
        uint32_t textureCount      = static_cast<uint32_t>(asset->textures.size());
        uint32_t materialCount     = static_cast<uint32_t>(asset->materials.size());
        uint32_t nodeCount         = static_cast<uint32_t>(asset->nodes.size());
        uint32_t skinsCount        = static_cast<uint32_t>(asset->skins.size()); 
        uint32_t jointCount        = 0;

        LOG("meshCount: {}, textureCount: {}, materialCount: {}, nodeCount: {}, skinsCount: {}", 
            meshCount, textureCount, materialCount, nodeCount, skinsCount);
        // Acquire spans, set type, load resources
        int32_t pendingCount = 0;

        // timer
        uint64_t tGeometry    = 0;
        uint64_t tTextures    = 0;
        uint64_t tMaterials   = 0;
        uint64_t tHierarchy   = 0;
        uint64_t tSkins       = 0;
        uint64_t t            = 0;   

        std::vector<VertexLayout> meshLayouts;


        if (meshCount > 0)
        {
            pending->Info.GeometrySpan = renderCtx.Geometry.AcquireSpan(meshCount);
            pending->Info.Type        |= AssetType::Geometry;
            ++pendingCount;  

            pending->Info.BoundingSphereSpan = sceneCtx.AssetBoundingSpheres.AcquireSpan(meshCount);  
            ++pendingCount; 


            t = Timer::GetGlobalTicksNS();
            LoadGeometry(uploadCtx, devCtx, renderCtx, *asset, pending, meshLayouts);
            tGeometry = Timer::GetGlobalTicksNS() - t;
        }

        if (textureCount > 0)
        {
            pending->Info.TextureSpan = renderCtx.Textures.AcquireSpan(textureCount);
            pending->Info.Type       |= AssetType::Texture;
            ++pendingCount; 

            t = Timer::GetGlobalTicksNS();
            LoadTextures(uploadCtx, devCtx, *asset, pending);
            tTextures = Timer::GetGlobalTicksNS() - t;
        }

        if (materialCount > 0)
        {
            pending->Info.MaterialSpan = sceneCtx.AssetMaterials.AcquireSpan(materialCount);
            pending->Info.Type        |= AssetType::Material;
            ++pendingCount;  

            t = Timer::GetGlobalTicksNS();
            LoadMaterials(*asset, pending); 
            tMaterials = Timer::GetGlobalTicksNS() - t;
        }
        if (nodeCount > 0)
        {
            pending->Info.HierarchySpan = sceneCtx.AssetHierarchy.AcquireSpan(nodeCount);
            ++pendingCount;

            pending->Info.TRSSpan = sceneCtx.AssetTransforms.AcquireSpan(nodeCount);
            ++pendingCount;

            if (skinsCount > 0) {
                pending->Info.Type        |= AssetType::Skeleton;

                for (auto& skin : asset->skins) {
                    jointCount += static_cast<uint32_t>(skin.joints.size());
                }
 
                if (jointCount > 0) {
                    pending->Info.SkinJointSpan = sceneCtx.AssetSkinJoints.AcquireSpan(jointCount);
                    ++pendingCount;
                }


                pending->Info.SkinSpan = renderCtx.Skins.AcquireSpan(skinsCount);
                ++pendingCount;
            }
            std::unordered_map<uint32_t, uint32_t> gltfToLocal; 

            t = Timer::GetGlobalTicksNS();
            LoadHierarchy(*asset, pending, meshLayouts, gltfToLocal);
            tHierarchy = Timer::GetGlobalTicksNS() - t;  


            if (skinsCount > 0) {
                t = Timer::GetGlobalTicksNS();
                LoadSkins(uploadCtx, devCtx, *asset, pending, gltfToLocal);
                tSkins = Timer::GetGlobalTicksNS() - t;
            }
        }
        uint64_t tTotal = Timer::GetGlobalTicksNS() - tParseStart;
        LOG("[Load Times] \n '{}' : \n Parse: {:.2f}ms \n Geometry: {:.2f}ms \n Textures: {:.2f}ms \n Materials: {:.2f}ms \n Hierarchy: {:.2f}ms \n Skins: {:.2f}ms \n Total: {:.2f}ms",
            pending->Info.Path.string(),
            (tParseEnd - tParseStart) / 1e6,
            tGeometry  / 1e6,
            tTextures  / 1e6,
            tMaterials / 1e6,
            tHierarchy / 1e6,
            tSkins     / 1e6,
            tTotal     / 1e6);


        pending->PendingCount.store(pendingCount, std::memory_order_relaxed);
        LOG("Asset '{}' pendingCount set to {}", pending->Info.Name, pendingCount);


        // Dispatch to managers
        if (meshCount     > 0) {
            renderCtx.Geometry.AddCommand(GeometryCommands::Ready{ pending });
            sceneCtx.AssetBoundingSpheres.AddCommand(BoundingSphereCommands::Ready{ pending });
        }
        if (textureCount  > 0) renderCtx.Textures.AddCommand(TextureCommands::Ready{ pending});
        if (materialCount > 0) sceneCtx.AssetMaterials.AddCommand(MaterialCommands::Ready{ pending });
        if (nodeCount     > 0) {
            sceneCtx.AssetHierarchy.AddCommand(HierarchyCommands::Ready{ pending });
            sceneCtx.AssetTransforms.AddCommand(TRSCommands::Ready{ pending });

             if (skinsCount > 0 && jointCount > 0) {sceneCtx.AssetSkinJoints.AddCommand(SkinJointCommands::Ready{ pending });}
             if (skinsCount > 0 ) {renderCtx.Skins.AddCommand(SkinCommands::Ready{ pending });}
        }
    }

    void Inspect(const std::filesystem::path& path)
    {
        auto asset = ParseGltf(path);
        if (!asset)
            return;

        LOG("[GltfLoader] === glTF: {} ===", path.filename().string());
        LOG("[GltfLoader] Meshes: {}", asset->meshes.size());
        for (auto& mesh : asset->meshes)
            LOG("[GltfLoader]   - {} ({} primitives)", mesh.name, mesh.primitives.size());
        LOG("[GltfLoader] Materials: {}", asset->materials.size());
        for (auto& mat : asset->materials)
            LOG("[GltfLoader]   - {}", mat.name);
        LOG("[GltfLoader] Animations: {}", asset->animations.size());
        for (auto& anim : asset->animations)
            LOG("[GltfLoader]   - {} ({} channels)", anim.name, anim.channels.size());
        LOG("[GltfLoader] Skins: {}", asset->skins.size());
        for (auto& skin : asset->skins)
            LOG("[GltfLoader]   - {} ({} joints)", skin.name, skin.joints.size());
        LOG("[GltfLoader] Textures: {}", asset->textures.size());
        LOG("[GltfLoader] Nodes: {}", asset->nodes.size());
    }
}