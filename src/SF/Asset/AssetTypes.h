#pragma once
#include <cstdint>
#include <atomic>
#include <string>
#include <filesystem>
#include <vector>
#include "SF/Managers/GeometryManager.h"
#include "SF/Managers/TextureManager.h" 
#include "SF/Managers/SkinManager.h"  

#include "SF/Material/MaterialTypes.h"
#include "SF/Managers/HierarchyManager.h" 
#include "SF/Managers/PrimitiveManager.h"
#include "SF/Managers/TRSManager.h"
#include "SF/Managers/SkinJointManager.h" 
#include "SF/Managers/BoundingSphereManager.h"

#include "SF/Animation/AnimationTypes.h"

namespace SF {


namespace fs = std::filesystem;  

class AssetManager; // forward declaration


enum class AssetType : uint32_t
{
    None      = 0,
    Ready     = 1 << 0,   // new

    Geometry  = 1 << 1,   // was 1 << 0
    Texture   = 1 << 2,   // was 1 << 1
    Material  = 1 << 3,   // was 1 << 2
    Skeleton  = 1 << 4,   // was 1 << 3
    Animation = 1 << 5,   // was 1 << 4

    Mesh         = Geometry | Texture | Material,
    SkinnedMesh  = Geometry | Texture | Material | Skeleton,
    AnimatedMesh = Geometry | Texture | Material | Skeleton | Animation,
};

inline AssetType operator|(AssetType a, AssetType b) { return (AssetType)((uint32_t)a | (uint32_t)b); }
inline AssetType operator&(AssetType a, AssetType b) { return (AssetType)((uint32_t)a & (uint32_t)b); }
 
inline AssetType& operator|=(AssetType& a, AssetType b) { a = a | b; return a; } 


// -----------------------------------------------------------------------
// Asset — the actual data, ref counted, filled in by upload thread
// -----------------------------------------------------------------------
struct Asset
{
    uint32_t Index;
    uint32_t Generation { 0 }; 
    AssetType Type{ AssetType::None };
    std::string Name;
    fs::path Path;
    // Filled in by upload thread once type is determined 
    PoolSpan<HierarchyNode>    HierarchySpan;
    PoolSpan<TRSNode>          TRSSpan;
    PoolSpan<SkinJoint>        SkinJointSpan;
    PoolSpan<BoundingSphere>   BoundingSphereSpan;
    PoolSpan<Material>         MaterialSpan;
    PoolSpan<Primitive>        PrimitiveSpan;

    // renderthread
    PoolSpan<GeometryResource> GeometrySpan;
    PoolSpan<TextureResource>  TextureSpan; 
    PoolSpan<SkinResource>     SkinSpan;

    // general non flattenable data
    std::vector<AnimationClip> Animations;
    std::vector<uint32_t> PerNodeSkinJointIndex;


    bool Has(AssetType flag) const { return (Type & flag) != AssetType::None; }
};

// temporarily used when loading the asset
struct AssetResources
{
    std::vector<HierarchyNode>    HierarchyNodes;
    std::vector<TRSNode>          TRSNodes;
    std::vector<SkinJoint>        SkinJoints;
    std::vector<BoundingSphere>   BoundingSpheres;
    std::vector<Material>     Materials;
    std::vector<Primitive>        Primitives;

    // renderthread  
    std::vector<GeometryResource> Geometry;
    std::vector<TextureResource>  Textures;
    std::vector<SkinResource>     Skins;


    // general non flattenable data
    std::vector<AnimationClip> Animations; 

    // 
    std::vector<uint32_t> PerNodeSkinJointIndex;
};

struct PendingAsset
{
    Asset Info;
    AssetResources Resources;
    std::atomic<int32_t> PendingCount { 0 }; 
    
    void DecrementPending() { PendingCount.fetch_sub(1, std::memory_order_release); }   
};

struct AssetHandle
{
    AssetManager* Manager    { nullptr };
    size_t        Index      { SIZE_MAX };
    uint32_t      Generation { 0 };

    bool IsValid() const;  // generation check only, check when assigning after loading an asset.
    bool IsReady() const;  // Ready bit, is asset done loading (doesn't check generation)

    std::string Name() const; 
    explicit operator bool() const;
    Asset& operator*()  const;
    Asset* operator->() const;
};

} // namespace SF
