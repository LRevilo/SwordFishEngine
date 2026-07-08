#include "SF/Asset/GltfLoader.h"
#include "SF/Renderer/RenderUtils.h" 
#include "SF/Contexts/UploadContext.h"
#include "SF/Contexts/DeviceContext.h" 
#include "SF/Contexts/RenderContext.h"
#include "SF/Contexts/SceneContext.h"   

#include "SF/Scene/ObjectHeader.h"
#include "SF/Geometry/GeometryTypes.h"
#include "SF/Material/MaterialTypes.h"
#include "SF/Animation/AnimationTypes.h"


#include <unordered_set>
#include <queue>
#include <numeric>


#include <fastgltf/core.hpp>
#include <fastgltf/types.hpp>
#include <fastgltf/tools.hpp>



#include "SF/Maths/Maths.h"
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/matrix_transform.hpp>


#include "SF/Asset/GltfUtils.h"



#include <future>   
#include "SF/Core/Timer.h"
#include "SF/Core/Log.h"

namespace SF {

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

    VertexType DetectVertexType(const fastgltf::Primitive& primitive)
    {
        VertexLayout layout = (VertexLayout)0;
        auto Check = [&](const char* name, VertexLayout flag) {
            if (primitive.findAttribute(name) != primitive.attributes.end())
                layout = (VertexLayout)((uint32_t)layout | (uint32_t)flag);
        };
        Check("POSITION",   VertexLayout::Position);
        Check("NORMAL",     VertexLayout::Normal);
        Check("TANGENT",    VertexLayout::Tangent);
        Check("TEXCOORD_0", VertexLayout::UV0);
        Check("TEXCOORD_1", VertexLayout::UV1);
        Check("JOINTS_0",   VertexLayout::Joints);
        Check("WEIGHTS_0",  VertexLayout::Weights);

        auto Has = [&](VertexLayout mask) {
            return ((uint32_t)layout & (uint32_t)mask) == (uint32_t)mask;
        };


        //return VertexType::Simple;  
        //return VertexType::Full;    

        
        if (Has(VertexLayout::Joints) && Has(VertexLayout::Weights))   return VertexType::Full;
        if (Has(VertexLayout::Tangent))                                return VertexType::Tangents;
        if (Has(VertexLayout::Position))                               return VertexType::Simple;
        //fall back
        return VertexType::Simple;
    }


    Mesh LoadPrimitive(const fastgltf::Asset& asset, const fastgltf::Primitive& primitive, const std::string& name)
    {
        Mesh result;
        result.name = name;

        GltfUtils::LoadIndices(asset, primitive, result.Indices);

        VertexType vertType  = DetectVertexType(primitive);
        size_t     vertCount = GltfUtils::GetVertexCount(asset, primitive);

        if (vertType == VertexType::Full)
        {
            auto& verts = result.Vertices.Data.emplace<std::vector<VertexFull>>(vertCount);
            GltfUtils::LoadAttribute(asset, primitive, "POSITION",   verts, &VertexFull::position);
            GltfUtils::LoadAttribute(asset, primitive, "NORMAL",     verts, &VertexFull::normal);
            GltfUtils::LoadAttribute(asset, primitive, "TANGENT",    verts, &VertexFull::tangent);  
            GltfUtils::LoadVecComponent(asset, primitive, "TEXCOORD_0", verts, &VertexFull::uv0x, 0);
            GltfUtils::LoadVecComponent(asset, primitive, "TEXCOORD_0", verts, &VertexFull::uv0y, 1);  
            GltfUtils::LoadAttribute(asset, primitive, "TEXCOORD_1", verts, &VertexFull::uv1);
            GltfUtils::LoadAttribute(asset, primitive, "WEIGHTS_0",  verts, &VertexFull::weights);
            GltfUtils::LoadAttribute(asset, primitive, "JOINTS_0",   verts, &VertexFull::joints);
        }
        else if (vertType == VertexType::Tangents)
        {
            auto& verts = result.Vertices.Data.emplace<std::vector<VertexTangents>>(vertCount);
            GltfUtils::LoadAttribute(asset, primitive, "POSITION",   verts,    &VertexTangents::position);
            GltfUtils::LoadAttribute(asset, primitive, "NORMAL",     verts,    &VertexTangents::normal);
            GltfUtils::LoadAttribute(asset, primitive, "TANGENT",    verts,    &VertexTangents::tangent);
            GltfUtils::LoadVecComponent(asset, primitive, "TEXCOORD_0", verts, &VertexTangents::uv0x, 0);
            GltfUtils::LoadVecComponent(asset, primitive, "TEXCOORD_0", verts, &VertexTangents::uv0y, 1);
        }
        else
        {
            auto& verts = result.Vertices.Data.emplace<std::vector<VertexSimple>>(vertCount);
            GltfUtils::LoadAttribute(asset, primitive, "POSITION",   verts, &VertexSimple::position);
            GltfUtils::LoadAttribute(asset, primitive, "NORMAL",     verts, &VertexSimple::normal);
            GltfUtils::LoadVecComponent(asset, primitive, "TEXCOORD_0", verts, &VertexSimple::uv0x, 0);
            GltfUtils::LoadVecComponent(asset, primitive, "TEXCOORD_0", verts, &VertexSimple::uv0y, 1); 
        }

        result.Vertices.VertexID = vertType;

        std::string vertTypeString = "None";
        switch (vertType) {
            case VertexType::Full:     vertTypeString = "Full";     break;
            case VertexType::Tangents: vertTypeString = "Tangents"; break;
            case VertexType::Simple:   vertTypeString = "Simple";   break;
        }
        LOG("[GltfLoader] Loaded '{}' - {} vertices, {} indices, type: {}",
            result.name, vertCount, result.Indices.size(), vertTypeString);

        return result;
    }

   
void LoadGeometry(
    const fastgltf::Asset& asset,
    std::vector<Mesh>& outMeshes,
    std::vector<Primitive>& outPrimitives,
    std::vector<BoundingSphere>& outBoundingSpheres,
    std::vector<std::vector<uint32_t>>& outMeshPrimitiveSlots,
    std::optional<Maths::Mat3> correction)
{
    LOG("LoadGeometry start");

    // One slot list per mesh — indexed by meshIdx
    // Each inner vector contains the primitive slot indices for that mesh
    // Only valid (non-empty) primitives get a slot
    auto& meshSlots = outMeshPrimitiveSlots;
    meshSlots.resize(asset.meshes.size());

    // Running counter — increments only for valid primitives
    // Used as a relative ID into outMeshes, outPrimitives, outBoundingSpheres
    uint32_t slot = 0;

    for (size_t meshIdx = 0; meshIdx < asset.meshes.size(); meshIdx++)
    {
        auto& gltfMesh  = asset.meshes[meshIdx];
        auto& primSlots = meshSlots[meshIdx];

        // Reserve max possible — actual count may be less if primitives are skipped
        primSlots.reserve(gltfMesh.primitives.size());

        for (size_t primIdx = 0; primIdx < gltfMesh.primitives.size(); primIdx++)
        {
            auto& gltfPrim = gltfMesh.primitives[primIdx];
    
            // Load raw vertex/index data for this primitive into a cpu Mesh
            // Name is mesh name + primitive index for debugging
            Mesh cpuMesh = LoadPrimitive(asset, gltfPrim,
                std::string(gltfMesh.name) + "_" + std::to_string(primIdx));

            // Skip empty primitives — no slot assigned, no entry in output vectors
            if (cpuMesh.Vertices.Size() == 0) {
                LOG_ERROR("[GltfLoader] Empty primitive '{}' skipped", cpuMesh.name);
            }
            // if no indices, generate them
            if (cpuMesh.Indices.empty())
            {
                cpuMesh.Indices.resize(cpuMesh.Vertices.Size());
                std::iota(cpuMesh.Indices.begin(), cpuMesh.Indices.end(), 0);
            }
            // Apply axis correction to vertex data before bounding sphere computation
            // so the bounding sphere is also in the corrected space
            if (correction) {
                std::visit([&](auto& verts) {
                    for (auto& v : verts)
                        ApplyAxisCorrection(v, *correction);
                }, cpuMesh.Vertices.Data);
            }




            // All IDs are RELATIVE at this point (0-based within this asset)
            // They will be offset by span starts in the fixup phase
            Primitive prim;
            prim.GeometryID       = slot;       // relative index into outMeshes
            prim.BoundingSphereID = slot;       // relative index into outBoundingSpheres
            prim.VertexType       = (uint8_t)cpuMesh.Vertices.VertexID; // vertex type, no offset needed.
            prim.MaterialID       = gltfPrim.materialIndex.has_value()  // relative index into this models material span
                                    ? static_cast<uint32_t>(gltfPrim.materialIndex.value()) 
                                    : INVALID_ID;

            // Record this slot so LoadHierarchy can link nodes to their primitives
            primSlots.push_back(slot);
            outPrimitives.push_back(prim);
            outBoundingSpheres.push_back(ComputeBoundingSphere(cpuMesh));
            outMeshes.push_back(std::move(cpuMesh));

            slot++;
        }
    }

    LOG("LoadGeometry end - {} primitives loaded", slot);
}


MaterialType DetectMaterialType(const fastgltf::Material& gltfMat)
    {   
        bool hasTexture   = gltfMat.pbrData.baseColorTexture.has_value();
        bool hasNormal    = gltfMat.normalTexture.has_value();
        bool hasRoughness = gltfMat.pbrData.metallicRoughnessTexture.has_value();   
        
        LOG("Material '{}': hasTexture={} hasNormal={} hasRoughness={}", 
        gltfMat.name, hasTexture, hasNormal, hasRoughness);


        if (hasNormal && hasRoughness && hasTexture) {
            return MaterialType::PBR;
        }
        if (hasTexture) {
            return MaterialType::Texture;
        }  
        
        return MaterialType::Unlit;
    }

Material BuildMaterial(const fastgltf::Material& gltfMat, MaterialType type)
{
    Maths::Vec4 baseColor = {
        gltfMat.pbrData.baseColorFactor[0],
        gltfMat.pbrData.baseColorFactor[1],
        gltfMat.pbrData.baseColorFactor[2],
        gltfMat.pbrData.baseColorFactor[3]
    };
    LOG("Material '{}': alphaMode={} alphaCutoff={}", 
        gltfMat.name, 
        (int)gltfMat.alphaMode, 
        gltfMat.alphaCutoff);   
        
    switch (type)
    {
        case MaterialType::PBR:
        {
            LOG("MaterialType: PBR");
            MaterialPBR mat;
            mat.BaseColor = baseColor;
            mat.Roughness = gltfMat.pbrData.roughnessFactor;
            mat.Metallic  = gltfMat.pbrData.metallicFactor;
            if (gltfMat.pbrData.baseColorTexture.has_value())
                mat.AlbedoTextureID    = static_cast<uint32_t>(gltfMat.pbrData.baseColorTexture->textureIndex);
            if (gltfMat.normalTexture.has_value())
                mat.NormalTextureID    = static_cast<uint32_t>(gltfMat.normalTexture->textureIndex);
            if (gltfMat.pbrData.metallicRoughnessTexture.has_value())
                mat.ORMTextureID = static_cast<uint32_t>(gltfMat.pbrData.metallicRoughnessTexture->textureIndex);
            return mat;
        }
        case MaterialType::Texture:
        {
            LOG("MaterialType: Texture");
            MaterialTexture mat;
            mat.BaseColor = baseColor;
            if (gltfMat.pbrData.baseColorTexture.has_value())
                mat.AlbedoTextureID = static_cast<uint32_t>(gltfMat.pbrData.baseColorTexture->textureIndex);
            return mat;
        }
        default:
        {
            LOG("MaterialType: Unlit");
            MaterialUnlit mat;
            mat.BaseColor = baseColor;
            return mat;
        }
    }
}





void LoadTextures(
    const fastgltf::Asset& asset,
    std::vector<DecodedImage>& outImages,
    std::vector<VkFormat>& outFormats)
{
    LOG("LoadTextures start");

    // Default all textures to sRGB — color data
    // Linear data textures (normal, roughness, metallic, occlusion) will be overridden below
    outFormats.assign(asset.textures.size(), VK_FORMAT_R8G8B8A8_SRGB);

    // Scan materials to determine which textures are linear data (UNORM)
    // These must NOT have gamma correction applied when sampled in the shader
    for (auto& mat : asset.materials)
    {
        if (mat.pbrData.metallicRoughnessTexture.has_value())
            outFormats[mat.pbrData.metallicRoughnessTexture->textureIndex] = VK_FORMAT_R8G8B8A8_UNORM;
        if (mat.normalTexture.has_value())
            outFormats[mat.normalTexture->textureIndex] = VK_FORMAT_R8G8B8A8_UNORM;
        if (mat.occlusionTexture.has_value())
            outFormats[mat.occlusionTexture->textureIndex] = VK_FORMAT_R8G8B8A8_UNORM;
    }

    // Decode all textures in parallel
    // Each texture is decoded into raw RGBA pixel data on the CPU
    outImages.resize(asset.textures.size());
    std::vector<std::future<void>> futures;
    futures.reserve(asset.textures.size());

    uint64_t tDecodeStart = Timer::GetGlobalTicksNS();
    for (size_t i = 0; i < asset.textures.size(); i++)
        futures.push_back(std::async(std::launch::async, [&, i]() {
            Log::SetThreadName("Decode_" + std::to_string(i));
            outImages[i] = DecodeImage(asset, i);
        }));

    for (auto& f : futures) f.get();
    LOG("[Timing] DecodeTextures: {:.2f}ms", (Timer::GetGlobalTicksNS() - tDecodeStart) / 1e6);

    LOG("LoadTextures end — {} images decoded", outImages.size());
}




    //  Load materials, remap texture IDs, fill pending resources 
    void LoadMaterials(
        const fastgltf::Asset& asset, 
        std::vector<Material>& outMaterials)
    {   
        LOG("LoadMaterials start");

        for (auto& gltfMat : asset.materials)
        {
            MaterialType    type    = DetectMaterialType(gltfMat); 
            //MaterialType type = MaterialType::PBR;
            Material materialData = BuildMaterial(gltfMat, type); 
            PipelineFlags::SetBlendMode(materialData.Flags, BlendMode::Masked);
           
            outMaterials.push_back(materialData);
        }
     
        LOG("LoadMaterials end");
    }

    void LoadHierarchy(
        const fastgltf::Asset& asset,
        std::vector<HierarchyNode>& outNodes,
        std::vector<TRS>& outTRS,
        std::vector<SkinJoint>& outSkinJoints,
        const std::vector<std::vector<uint32_t>>& meshPrimitiveSlots,
        std::unordered_map<uint32_t, uint32_t>& outGltfToLocal,
        std::optional<TRS> transformCorrection)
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
            TRS trs;
            std::visit([&](auto& transform)
            {
                using T = std::decay_t<decltype(transform)>;
                if constexpr (std::is_same_v<T, fastgltf::TRS>)
                {
                    trs.Translation = { transform.translation[0], transform.translation[1], transform.translation[2] };
                    trs.Rotation    = { transform.rotation[0], transform.rotation[1], transform.rotation[2], transform.rotation[3] };
                    trs.Scale       = { transform.scale[0], transform.scale[1], transform.scale[2] };
                }
                else if constexpr (std::is_same_v<T, fastgltf::math::fmat4x4>)
                {
                    Maths::Mat4 matrix;
                    memcpy(&matrix, &transform, sizeof(Maths::Mat4));
                    Maths::Vec3 skew;
                    Maths::Vec4 perspective;
                    Maths::Decompose(matrix, trs.Translation, trs.Rotation, trs.Scale, skew, perspective);
                }
            }, gltfNode.transform);  

            if (myLocal == 0)
            {
                // Strip axis correction nodes
                if (!gltfNode.meshIndex.has_value() && !gltfNode.skinIndex.has_value())
                {
                    trs.Translation = { 0, 0, 0 };
                    trs.Rotation    = { 0, 0, 0, 1 };
                    trs.Scale       = { 1, 1, 1 };
                }
                // Apply default transform on top
                if (transformCorrection.has_value())
                {
                    const TRS& def = transformCorrection.value();
                    trs.Translation += def.Translation;
                    trs.Rotation     = trs.Rotation * def.Rotation;
                    trs.Scale       *= def.Scale;
                }
            }

            outTRS.push_back(trs);

            // HierarchyNode
            // All indices are RELATIVE (0-based within this asset)
            // They will be offset by span starts in the fixup phase
            HierarchyNode node;
            node.Index       = myLocal;           // relative — index into outNodes
            node.ParentIndex = (parentLocalIndex == INVALID_ID) ? INVALID_ID : parentLocalIndex;  // relative — index into outNodes
            node.Name        = gltfNode.name;
            node.IsBone      = boneSet.contains(gltfIndex);

            if (gltfNode.skinIndex.has_value())
                node.SkinIndex = gltfNode.skinIndex.value();

            if (gltfNode.meshIndex.has_value())
            {
                uint32_t meshIdx   = gltfNode.meshIndex.value();
                auto&    primSlots = meshPrimitiveSlots[meshIdx];

                if (!primSlots.empty())
                {
                    // PrimitiveSpan is RELATIVE
                    // Start = first slot index into outPrimitives (relative)
                    // Count = number of valid primitives for this mesh
                    // MaterialID was already filled in LoadGeometry
                    node.PrimitiveSpan = { primSlots[0], static_cast<uint32_t>(primSlots.size()) };
                }
            }

            // Children will occupy the next N slots after all currently queued nodes
            // childrenLocalStart is RELATIVE — index into outNodes
            uint32_t childCount = static_cast<uint32_t>(gltfNode.children.size());
            if (childCount > 0)
            {
                uint32_t childrenLocalStart = nextLocalIndex + static_cast<uint32_t>(queue.size());
                node.Children = { childrenLocalStart, childCount }; // relative
                for (uint32_t childIdx : gltfNode.children)
                    queue.push({ childIdx, myLocal });
            }

            outNodes.push_back(node);
        }

        LOG("Total nodes processed: {}", nextLocalIndex);

        // Fill skin joints in skin joint list order.
        // Each skin defines an ordered list of joint node indices — this order matches
        // the bone indices stored in vertex data (JOINTS_0).
        // We remap gltf node indices to our hierarchy indices using gltfToLocal.
        // LocalIndex is RELATIVE to the instance's TransformSpan.Start
        // DO NOT offset by HierarchySpan.Start — each instance adds its own base offset at runtime 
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
                        sj.LocalIndex = gltfToLocal[skin.joints[i]]; // relative
                        //memcpy(&sj.InverseBindMatrix, &mat, sizeof(Maths::Mat4)); 
                        Maths::Mat4 mat4;
                        memcpy(&mat4, &mat, sizeof(Maths::Mat4));
                        sj.InverseBindMatrix = Maths::Mat4x3::FromMat4(mat4);
                        outSkinJoints.push_back(sj);
                    });
            }
            else
            {
                for (uint32_t i = 0; i < skin.joints.size(); i++)
                {
                    SkinJoint sj;
                    sj.SkinIndex         = skinIdx;
                    sj.LocalIndex        = gltfToLocal[skin.joints[i]]; // relative
                    sj.InverseBindMatrix = Maths::Mat4x3(1.0f);
                    outSkinJoints.push_back(sj);
                }
            }
        }

        // output the local node map
        outGltfToLocal = gltfToLocal;
        LOG("LoadHierarchy end");
    }


void LoadAnimations(
    const fastgltf::Asset& asset,
    std::vector<AnimationClip>& outClips,
    const std::unordered_map<uint32_t, uint32_t>& gltfToLocal)
{
    LOG("LoadAnimations start");
    outClips.reserve(asset.animations.size());

    for (auto& anim : asset.animations)
    {
        AnimationClip clip;
        clip.Name = anim.name;

        for (auto& channel : anim.channels)
        {
            if (!channel.nodeIndex.has_value()) continue;

            auto it = gltfToLocal.find(static_cast<uint32_t>(channel.nodeIndex.value()));
            if (it == gltfToLocal.end()) continue;

            AnimationChannel animChannel;
            animChannel.NodeLocalIndex = it->second;

            // Target property
            switch (channel.path)
            {
                case fastgltf::AnimationPath::Translation: animChannel.Property = AnimationTargetProperty::Translation; break;
                case fastgltf::AnimationPath::Rotation:    animChannel.Property = AnimationTargetProperty::Rotation;    break;
                case fastgltf::AnimationPath::Scale:       animChannel.Property = AnimationTargetProperty::Scale;       break;
                default: continue;
            }

            // Sampler
            auto& sampler = anim.samplers[channel.samplerIndex];

            switch (sampler.interpolation)
            {
                case fastgltf::AnimationInterpolation::Linear:      animChannel.Interpolation = AnimationInterpolation::Linear;      break;
                case fastgltf::AnimationInterpolation::Step:        animChannel.Interpolation = AnimationInterpolation::Step;        break;
                case fastgltf::AnimationInterpolation::CubicSpline: animChannel.Interpolation = AnimationInterpolation::CubicSpline; break;
            }

            // Times (input accessor)
            auto& timeAccessor = asset.accessors[sampler.inputAccessor];
            animChannel.Times.reserve(timeAccessor.count);
            fastgltf::iterateAccessor<float>(asset, timeAccessor, [&](float t)
            {
                animChannel.Times.push_back(t);
                clip.Duration = Maths::Max(clip.Duration, t);
            });

            // Values (output accessor)
            auto& valueAccessor = asset.accessors[sampler.outputAccessor];
            animChannel.Values.reserve(valueAccessor.count);

            if (animChannel.Property == AnimationTargetProperty::Rotation)
            {
                fastgltf::iterateAccessor<fastgltf::math::fvec4>(asset, valueAccessor,
                    [&](fastgltf::math::fvec4 v)
                    {
                        animChannel.Values.push_back({ v.x(), v.y(), v.z(), v.w() });
                    });
            }
            else
            {
                fastgltf::iterateAccessor<fastgltf::math::fvec3>(asset, valueAccessor,
                    [&](fastgltf::math::fvec3 v)
                    {
                        animChannel.Values.push_back({ v.x(), v.y(), v.z(), 0.0f });
                    });
            }

            clip.Channels.push_back(std::move(animChannel));
        }   
        
        // Translation (0) first, then Rotation (1), then Scale (2).
        std::sort(clip.Channels.begin(), clip.Channels.end(), [](const AnimationChannel& a, const AnimationChannel& b) {
            return (uint8_t)a.Property < (uint8_t)b.Property;
        });  


        // // build per-node channel lookup
        // // NodeChannels[localNodeIndex] = list of channel indices targeting that node
        // uint32_t maxNodeIndex = 0;
        // for (auto& ch : clip.Channels)
        //     maxNodeIndex = Maths::Max(maxNodeIndex, ch.NodeLocalIndex);
        // 
        // clip.NodeChannels_.resize(maxNodeIndex + 1);
        // for (uint32_t i = 0; i < clip.Channels.size(); i++)
        //     clip.NodeChannels_[clip.Channels[i].NodeLocalIndex].push_back(i);

        // ---------------------


        // find max node index to size the vector
        // uint32_t maxNodeIndex = 0;
        // for (auto& ch : clip.Channels)
        //     maxNodeIndex = Maths::Max(maxNodeIndex, ch.NodeLocalIndex);
        // 
        // clip.NodeChannels.resize(maxNodeIndex + 1);
        // 
        // for (uint32_t i = 0; i < (uint32_t)clip.Channels.size(); i++)
        // {
        //     auto& ch  = clip.Channels[i];
        //     auto& nch = clip.NodeChannels[ch.NodeLocalIndex];
        //     switch (ch.Property)
        //     {
        //         case AnimationTargetProperty::Translation: nch.TranslationChannel = i; break;
        //         case AnimationTargetProperty::Rotation:    nch.RotationChannel    = i; break;
        //         case AnimationTargetProperty::Scale:       nch.ScaleChannel       = i; break;
        //         default: break;
        //     }
        // }


        outClips.push_back(std::move(clip));
    }

    LOG("LoadAnimations end — {} clips loaded", outClips.size());
}


    void LoadSkins(
        const fastgltf::Asset& asset,
        std::vector<std::vector<uint32_t>>& outSkinJointOffsets,
        const std::unordered_map<uint32_t, uint32_t>& gltfToLocal,
        const std::unordered_map<uint32_t, uint32_t>& skinToMeshNode)
    {
        LOG("LoadSkins start");
        outSkinJointOffsets.reserve(asset.skins.size());
        for (uint32_t skinIdx = 0; skinIdx < asset.skins.size(); skinIdx++)
        {
            auto& skin = asset.skins[skinIdx];
            uint32_t meshNodeLocal = skinToMeshNode.at(skinIdx);

            std::vector<uint32_t> jointOffsets;
            jointOffsets.reserve(skin.joints.size());
            for (auto joint : skin.joints) {
                // offset by meshNodeLocal, so that in shader code, we can just add the 
                // 'TransformID' to the 'joint offset' and have it get the correct bone matrix
                // rather than having to send a 'RootID' as well as the 'TransformID'
                jointOffsets.push_back(gltfToLocal.at(joint) - meshNodeLocal);
            }

            outSkinJointOffsets.push_back(std::move(jointOffsets));
        }
        LOG("LoadSkins end");
    }


    void ProcessLoad(Renderer::UploadContext& uploadCtx, Renderer::DeviceContext& devCtx,
                    Renderer::RenderContext& renderCtx, SceneContext& sceneCtx,
                    AssetCommand& _cmd)
    {

        auto& cmd    = std::get<AssetCommands::LoadModel>(_cmd);
        auto& pending = cmd.Pending;
        auto  ext     = cmd.Pending->Info.Path.extension().string();
        if (ext != ".gltf" && ext != ".glb") {LOG_WARN("No loader for model ext: {}", ext); return;};
        // ---- Parse ----
        uint64_t tParseStart = Timer::GetGlobalTicksNS();
        auto asset = ParseGltf(pending->Info.Path);
        if (!asset) {
            LOG_ERROR("[Upload] Failed to parse asset: {}", pending->Info.Path.string());
            return;
        }
        uint64_t tParseEnd = Timer::GetGlobalTicksNS();

        uint32_t meshCount     = static_cast<uint32_t>(asset->meshes.size());
        uint32_t textureCount  = static_cast<uint32_t>(asset->textures.size());
        uint32_t materialCount = static_cast<uint32_t>(asset->materials.size());
        uint32_t nodeCount     = static_cast<uint32_t>(asset->nodes.size());
        uint32_t skinsCount    = static_cast<uint32_t>(asset->skins.size());
        uint32_t jointCount    = 0;
        for (auto& skin : asset->skins) {
            jointCount += static_cast<uint32_t>(skin.joints.size());
        }
        LOG("Loading: {}",cmd.Pending->Info.Path.string());
        LOG("meshCount: {}, textureCount: {}, materialCount: {}, nodeCount: {}, skinsCount: {}, jointCount: {}",
            meshCount, textureCount, materialCount, nodeCount, skinsCount, jointCount);

        // ---- Phase 1: CPU Loading ----
        // All IDs stored are RELATIVE (0-based within this asset)
        // No GPU uploads, no manager interaction here

        // meshPrimitiveSlots[meshIdx][primIdx] = index into resources.Primitives
        // Used by LoadHierarchy to link nodes to their primitives
        std::vector<std::vector<uint32_t>> meshPrimitiveSlots;

        // Raw vertex/index data per primitive — uploaded to GPU in phase 2
        std::vector<Mesh> cpuMeshes;

        // Fills:
        //   cpuMeshes                       — raw vertex/index data, one per primitive
        //   resources.Primitives            — relative IDs, MaterialID = INVALID_ID for now
        //   resources.BoundingSpheres       — one per primitive
        //   meshPrimitiveSlots              — (meshIdx, primIdx) -> primitive slot index
        if (meshCount > 0) {
            LoadGeometry(*asset, cpuMeshes, pending->Resources.Primitives,
                        pending->Resources.BoundingSpheres, meshPrimitiveSlots, cmd.VertexAxisCorrection);     
        }

        // Decoded pixel data — uploaded to GPU in phase 2
        // textureFormats stores whether each texture is sRGB or UNORM
        std::vector<DecodedImage> cpuImages;
        std::vector<VkFormat>     textureFormats;
        if (textureCount > 0) {
            LoadTextures(*asset, cpuImages, textureFormats);
        }
        // Fills resources.Materials with relative material data
        // MaterialID on Primitive references index into this vector (relative)
        if (materialCount > 0) {
            LoadMaterials(*asset, pending->Resources.Materials); 
        }

        // Fills:
        //   resources.HierarchyNodes  — all indices relative, PrimitiveSpan relative
        //                               also fills prim.MaterialID (relative to resources.Materials)
        //   resources.TRSNodes        — one per node, same order as HierarchyNodes
        //   resources.SkinJoints      — joint.LocalIndex relative to HierarchyNodes
        std::unordered_map<uint32_t, uint32_t> gltfToLocal;
        if (nodeCount > 0) {
            LoadHierarchy(*asset, 
            pending->Resources.HierarchyNodes, 
            pending->Resources.TRSNodes,
            pending->Resources.SkinJoints, 
            meshPrimitiveSlots, 
            gltfToLocal,
            cmd.DefaultTransform); 
        }


        std::unordered_map<uint32_t, uint32_t> skinToMeshNode;
        for (uint32_t i = 0; i < pending->Resources.HierarchyNodes.size(); i++)
        {
            const HierarchyNode& node = pending->Resources.HierarchyNodes[i];
            if (node.SkinIndex != INVALID_ID)
                skinToMeshNode[node.SkinIndex] = i;
        } 

        std::vector<std::vector<uint32_t>> cpuSkinJointOffsets;
        // Fills resources.Skins with cpu side skin joint index data
        if (skinsCount > 0) {
            LoadSkins(*asset, cpuSkinJointOffsets, gltfToLocal, skinToMeshNode);  
        }
        LOG("skinsCount={} cpuSkinJointOffsets size={}", skinsCount, cpuSkinJointOffsets.size());  


        if (asset->animations.size() > 0) {
            LoadAnimations(*asset, pending->Resources.Animations, gltfToLocal);
        }


        // ---- Phase 2: GPU Upload ----
        // Upload CPU data to GPU now so we know exact counts
        // Any invalid/skipped resources won't be pushed, so vector sizes reflect reality

        // Upload each primitive's mesh to the geometry vertex/index buffer
        // Stores byte offsets into the big bindless geometry buffer
        for (auto& mesh : cpuMeshes) {
            pending->Resources.Geometry.push_back(
                Renderer::Upload::UploadMesh(uploadCtx, devCtx, renderCtx, mesh)); 
        }
        LOG("Uploaded Mesh");

        // Upload each texture with correct format
        // sRGB for color textures (albedo, emissive)
        // UNORM for data textures (normal, roughness, metallic, occlusion)
        for (size_t i = 0; i < cpuImages.size(); i++)
        {
            auto& img = cpuImages[i];
            if (!img.Data) continue;
            pending->Resources.Textures.push_back(
                Renderer::Upload::UploadTexture(uploadCtx, devCtx, img.Data, img.Width, img.Height, textureFormats[i]));
            free(img.Data);
        }
        LOG("Uploaded Textures");   

        // Upload skins — joint offsets stay relative
        // This is PER ASSET,
        // LoadSkins builds one vector<uint32_t> per skin, where each entry is the relative local hierarchy index of a joint, in JOINTS_0 order.
        // The TransformID in the SSBO is what makes it instance-specific — 
        // it's the span start that converts the relative joint index into an absolute transform buffer index at runtime in the shader.

        // In shader code, access the 'bone' transform like so:

        // uint* jointIndices = SkinAddress;
        // uint localIdx      = jointIndices[JOINTS_0.x];        // relative
        // mat4 bone          = transforms[TransformID + localIdx]; // TransformID = span start  

        for (auto& jointOffsets : cpuSkinJointOffsets) {
            pending->Resources.Skins.push_back(
                Renderer::Upload::UploadSkin(uploadCtx, devCtx, renderCtx, jointOffsets));
        }
        LOG("Uploaded Skins");
        // ---- Phase 3: Acquire spans based on ACTUAL uploaded counts ----
        // Spans now reflect exactly what was uploaded, including any skipped resources
        // Determine asset type as well.
        int32_t pendingCount = 0;

        if (!pending->Resources.Geometry.empty())
        {
            // Geometry span covers all uploaded primitives
            pending->Info.GeometrySpan       = renderCtx.Geometry.AcquireSpan(pending->Resources.Geometry.size());
            // Primitive span covers all primitives (including those with INVALID geometry)
            pending->Info.PrimitiveSpan      = sceneCtx.AssetPrimitives.AcquireSpan(pending->Resources.Primitives.size());
            // Bounding sphere span matches primitive count
            pending->Info.BoundingSphereSpan = sceneCtx.AssetBoundingSpheres.AcquireSpan(pending->Resources.BoundingSpheres.size());
            pending->Info.Type              |= AssetType::Geometry;
            pendingCount += 3;
        }

        if (!pending->Resources.Textures.empty())
        {
            pending->Info.TextureSpan = renderCtx.Textures.AcquireSpan(pending->Resources.Textures.size());
            pending->Info.Type       |= AssetType::Texture;
            ++pendingCount;
        }

        if (!pending->Resources.Materials.empty())
        {
            pending->Info.MaterialSpan = sceneCtx.AssetMaterials.AcquireSpan(pending->Resources.Materials.size());
            pending->Info.Type        |= AssetType::Material;
            ++pendingCount;
        }

        if (!pending->Resources.HierarchyNodes.empty())
        {
            pending->Info.HierarchySpan = sceneCtx.AssetHierarchy.AcquireSpan(pending->Resources.HierarchyNodes.size());
            pending->Info.TRSSpan       = sceneCtx.AssetTransforms.AcquireSpan(pending->Resources.TRSNodes.size());
            pendingCount += 2;

            if (!pending->Resources.SkinJoints.empty())
            {
                pending->Info.SkinJointSpan = sceneCtx.AssetSkinJoints.AcquireSpan(pending->Resources.SkinJoints.size());
                pending->Info.Type         |= AssetType::Skeleton;
                ++pendingCount;
            }

            if (!pending->Resources.Skins.empty())
            {
                pending->Info.SkinSpan = renderCtx.Skins.AcquireSpan(pending->Resources.Skins.size());
                ++pendingCount;
            }
        }
        // Animations don't have a 'manager', stored directly on the asset, no need for a span
        if (!pending->Resources.Animations.empty()){
            pending->Info.Type |= AssetType::Animation; 
        }

        // ---- Phase 4: Fix up relative IDs to absolute ----
        // Add span starts to convert all relative IDs to absolute manager indices

        // Fix hierarchy nodes
        // node.Index, ParentIndex, Children.Start all reference HierarchyNodes (relative -> absolute)
        // node.PrimitiveSpan.Start references Primitives (relative -> absolute)
        for (auto& node : pending->Resources.HierarchyNodes)
        {
            if (node.Index               != INVALID_ID) node.Index               += pending->Info.HierarchySpan.Start;
            if (node.ParentIndex         != INVALID_ID) node.ParentIndex         += pending->Info.HierarchySpan.Start;
            if (node.Children.Count       > 0)          node.Children.Start      += pending->Info.HierarchySpan.Start;
            if (node.PrimitiveSpan.Count  > 0)          node.PrimitiveSpan.Start += pending->Info.PrimitiveSpan.Start; 

            node.SkinJointIndex = INVALID_ID; // set to invalid by default.
        }

        // iterate through all the skinjoints, and fill in the skinjoint index for the corresponding nodes with skin joints 
        for (uint32_t j = 0; j < pending->Resources.SkinJoints.size(); j++)
        {
            const SkinJoint& sj = pending->Resources.SkinJoints[j];
            HierarchyNode& node = pending->Resources.HierarchyNodes[sj.LocalIndex];
            node.SkinJointIndex = pending->Info.SkinJointSpan.Start + j;
        }

        // Create additional mapping from Node->SkinJointIndex
        pending->Resources.PerNodeSkinJointIndex.reserve(pending->Resources.HierarchyNodes.size());
        for (auto& node : pending->Resources.HierarchyNodes)
            pending->Resources.PerNodeSkinJointIndex.push_back(node.SkinJointIndex);

        // Fix primitives
        // GeometryID references Geometry (relative -> absolute)
        // MaterialID references Materials (relative -> absolute)
        // BoundingSphereID references BoundingSpheres (relative -> absolute)
        for (auto& prim : pending->Resources.Primitives)
        {
            if (prim.GeometryID       != INVALID_ID) prim.GeometryID       += pending->Info.GeometrySpan.Start;
            if (prim.MaterialID       != INVALID_ID) prim.MaterialID       += pending->Info.MaterialSpan.Start;
            if (prim.BoundingSphereID != INVALID_ID) prim.BoundingSphereID += pending->Info.BoundingSphereSpan.Start;
        } 




        // applies offset to local texture ids (relative -> absolute)
        uint32_t textureOffset = pending->Info.TextureSpan.Start;
        for (auto& matData : pending->Resources.Materials)
            matData.Visit([textureOffset](auto& mat) {
                if constexpr (HasTextureIDs<decltype(mat)>)
                    mat.OffsetTextureIDs(textureOffset);
            });



        // ---- Phase 5: Dispatch to managers ----
        // Use resource vector sizes as ground truth for what was actually loaded

        pending->PendingCount.store(pendingCount, std::memory_order_relaxed);
        LOG("Asset '{}' pendingCount set to {}", pending->Info.Name, pendingCount);

        if (!pending->Resources.Geometry.empty())
        {
            renderCtx.Geometry.AddCommand(GeometryCommands::Ready{ pending });
            sceneCtx.AssetPrimitives.AddCommand(PrimitiveCommands::Ready{ pending });
            sceneCtx.AssetBoundingSpheres.AddCommand(BoundingSphereCommands::Ready{ pending });
        }
        if (!pending->Resources.Textures.empty())
            renderCtx.Textures.AddCommand(TextureCommands::Ready{ pending });
        if (!pending->Resources.Materials.empty())
            sceneCtx.AssetMaterials.AddCommand(MaterialCommands::Ready{ pending });
        if (!pending->Resources.HierarchyNodes.empty())
        {
            sceneCtx.AssetHierarchy.AddCommand(HierarchyCommands::Ready{ pending });
            sceneCtx.AssetTransforms.AddCommand(TRSCommands::Ready{ pending });

            if (!pending->Resources.SkinJoints.empty())
                sceneCtx.AssetSkinJoints.AddCommand(SkinJointCommands::Ready{ pending });
            if (!pending->Resources.Skins.empty())
                renderCtx.Skins.AddCommand(SkinCommands::Ready{ pending });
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






} // namespace SF
