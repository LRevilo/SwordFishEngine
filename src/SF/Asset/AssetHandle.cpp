#include "SF/Asset/AssetHandle.h"
#include "SF/Asset/AssetTypes.h"
#include "SF/Asset/AssetManager.h"

namespace SF {



bool AssetHandle::IsValid() const
{
    if (!Manager || Index == SIZE_MAX) return false;
    return Manager->GetAsset(Index).Generation == Generation;
}   

bool AssetHandle::IsReady() const
{
    if (!Manager || Index == SIZE_MAX) return false;
    return (Manager->GetAsset(Index).Type & AssetType::Ready) == AssetType::Ready;
} 

std::string AssetHandle::Name() const    
{
    if (!Manager || Index == SIZE_MAX) return "Invalid";
    return Manager->GetAsset(Index).Name;
} 

AssetHandle::operator bool() const { return IsValid() && IsReady(); }
Asset& AssetHandle::operator*()  const { return Manager->GetAsset(Index); }
Asset* AssetHandle::operator->() const { return &Manager->GetAsset(Index); }

} // namespace SF
