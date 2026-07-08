#include "SF/API/Asset.h"
#include "SF/API/APIInternal.h"

namespace SF::Assets {

AssetHandle LoadModel(const std::string& name, fs::path path, ModelLoadOptions options)
{
    std::shared_ptr<PendingAsset> pending;
    AssetHandle handle = Internal::Scene->Assets.Load(name, path, &pending);
    Internal::Upload->AssetTasks.push(
        AssetCommands::LoadModel{ 
            pending, 
            options.DefaultTransform, 
            options.VertexAxisCorrection 
        }
    );
    return handle;
}



AssetHandle LoadSkybox(const std::string& name, fs::path path, SkyboxLoadOptions options)
{
    std::shared_ptr<PendingAsset> pending;
    AssetHandle handle = Internal::Scene->Assets.Load(name, path, &pending);
    Internal::Upload->AssetTasks.push(
        AssetCommands::LoadSkybox{ 
            pending
        }
    );
    return handle;
}

AssetHandle CreateModel(const std::string& name, Mesh mesh, Material material, CreateModelOptions options)
{
    std::shared_ptr<PendingAsset> pending;
    AssetHandle handle = Internal::Scene->Assets.Create(name, &pending);

    Internal::Upload->AssetTasks.push(
        AssetCommands::CreateModel{ 
            pending,
            mesh,
            material,
            options.DefaultTransform, 
            options.VertexAxisCorrection 
        }
    );
    return handle;
}
}