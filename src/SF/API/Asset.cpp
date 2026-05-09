#include "SF/API/Asset.h"
#include "SF/API/APIInternal.h"

namespace SF::Assets {

AssetHandle LoadModel(const char* name, const char* path, ModelLoadOptions options)
{
    std::shared_ptr<PendingAsset> pending;
    AssetHandle handle = Internal::Scene->Assets.Load(name, path, &pending);
    Internal::Upload->AssetTasks.push(AssetCommands::LoadModel{ 
        pending, 
        options.DefaultTransform, 
        options.VertexAxisCorrection 
    });
    return handle;
}

}