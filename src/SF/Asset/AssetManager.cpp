#include "SF/Asset/AssetManager.h" 
#include "SF/Core/Log.h"

namespace SF {

size_t AssetManager::AllocSlot()
{
    if (!m_FreeList.empty())
    {
        size_t index = m_FreeList.back();
        m_FreeList.pop_back();
        return index;
    }

    m_Assets.emplace_back();
    return m_Assets.size() - 1;
}

AssetHandle AssetManager::Load(
    const std::string& name, 
    const std::filesystem::path& path,
    std::shared_ptr<PendingAsset>* outPending)
{
    // Return existing handle if already loaded or in flight
    auto it = m_NameToIndex.find(name);
    if (it != m_NameToIndex.end())
    {
        Asset& asset = m_Assets[it->second];
        return AssetHandle { this, it->second, asset.Generation };
    }
 
    size_t index  = AllocSlot();
    Asset& asset  = m_Assets[index];
    asset.Name    = name;
    asset.Path    = path;
    asset.Index   = index;
 
    m_NameToIndex[name] = index;
 
    auto pending  = std::make_shared<PendingAsset>();
    pending->Info = asset;
    pending->PendingCount = UINT32_MAX;
    m_Pending.push_back(pending);
 
    if (outPending)
        *outPending = pending; // caller handles the command
    else if (OnLoad)
        OnLoad(pending);      // fallback to bound function
 
    return AssetHandle { this, index, asset.Generation };
}      

AssetHandle AssetManager::Create(
    const std::string& name, 
    std::shared_ptr<PendingAsset>* outPending)
{
    // Return existing handle if already loaded or in flight
    auto it = m_NameToIndex.find(name);
    if (it != m_NameToIndex.end())
    {
        Asset& asset = m_Assets[it->second];
        return AssetHandle { this, it->second, asset.Generation };
    }
 
    size_t index  = AllocSlot();
    Asset& asset  = m_Assets[index];
    asset.Name    = name;
    asset.Index   = index;
 
    m_NameToIndex[name] = index;
 
    auto pending  = std::make_shared<PendingAsset>();
    pending->Info = asset;
    pending->PendingCount = UINT32_MAX;
    m_Pending.push_back(pending);
 
    if (outPending)
        *outPending = pending; // caller handles the command
    else if (OnLoad)
        OnLoad(pending);      // fallback to bound function
 
    return AssetHandle { this, index, asset.Generation };
}   

void AssetManager::Free(size_t index)
{
    auto pending       = std::make_shared<PendingAsset>();
    pending->Info      = m_Assets[index];



    m_NameToIndex.erase(m_Assets[index].Name);

    uint32_t generation        = m_Assets[index].Generation + 1;
    m_Assets[index]            = {};
    m_Assets[index].Generation = generation;
    m_FreeList.push_back(index);

    if (OnFree) OnFree(pending);
}


AssetHandle AssetManager::Get(const std::string& name)
{
    auto it = m_NameToIndex.find(name);
    if (it == m_NameToIndex.end())
        return AssetHandle {};

    Asset& asset = m_Assets[it->second];
    return AssetHandle { this, it->second, asset.Generation };
}



const Asset& AssetManager::GetAsset(size_t index) const
{
    return m_Assets[index];
}

Asset& AssetManager::GetAsset(size_t index)
{
    return m_Assets[index];
}

void AssetManager::Tick()
{
    for (auto it = m_Pending.begin(); it != m_Pending.end(); )
    {
        PendingAsset& pending = **it; 
        if (pending.PendingCount.load(std::memory_order_acquire) != 0)
        {
            ++it;
            continue;
        }
        
        Asset& asset             = m_Assets[pending.Info.Index];
        asset.GeometrySpan       = pending.Info.GeometrySpan;
        asset.TextureSpan        = pending.Info.TextureSpan;
        asset.MaterialSpan       = pending.Info.MaterialSpan;
        asset.HierarchySpan      = pending.Info.HierarchySpan;
        asset.TRSSpan            = pending.Info.TRSSpan;
        asset.SkinJointSpan      = pending.Info.SkinJointSpan;
        asset.BoundingSphereSpan = pending.Info.BoundingSphereSpan;
        asset.PrimitiveSpan      = pending.Info.PrimitiveSpan; 
        asset.SkinSpan           = pending.Info.SkinSpan;

        // Non mananged data
        asset.Animations         = std::move(pending.Resources.Animations);
        asset.PerNodeSkinJointIndex = std::move(pending.Resources.PerNodeSkinJointIndex);
        // Set type last — Ready bit is the visibility gate
        asset.Type = pending.Info.Type | AssetType::Ready;
        LOG("Asset finalised: '{}' Type: {}", asset.Name, (uint32_t)asset.Type);
        //LOG("Asset finalised: '{}' MaterialSpan: Start={} Count={}", asset.Name, asset.MaterialSpan.Start, asset.MaterialSpan.Count);

        it = m_Pending.erase(it);
    }
}

int AssetManager::PendingAssetCount() {
    return m_Pending.size();
}



} // namespace SF
