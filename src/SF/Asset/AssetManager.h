#pragma once
#include "SF/Asset/AssetTypes.h"
#include "SF/Core/ResourceManager.h"
#include <functional>
#include <memory>
#include <vector>
#include <unordered_map>

namespace SF {

namespace fs = std::filesystem;   

class AssetManager
{
public:
    std::function<void(std::shared_ptr<PendingAsset>)> OnLoad;
    std::function<void(std::shared_ptr<PendingAsset>)> OnFree;

    AssetHandle  Load(
        const std::string& name, 
        const std::filesystem::path& path, 
        std::shared_ptr<PendingAsset>* outPending = nullptr); 
          
    AssetHandle Create(
    const std::string& name, 
    std::shared_ptr<PendingAsset>* outPending);
        
    AssetHandle  Get(const std::string& name);
    void         Free(size_t index);
    const Asset& GetAsset(size_t index) const;
    Asset&       GetAsset(size_t index);
    void         Tick();
    int          PendingAssetCount();

private:
    size_t AllocSlot();

    std::vector<Asset>                          m_Assets;
    std::vector<size_t>                         m_FreeList;
    std::unordered_map<std::string, size_t>     m_NameToIndex;
    std::vector<std::shared_ptr<PendingAsset>>  m_Pending;
};






} // namespace SF
