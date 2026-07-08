#pragma once
#include "SF/Asset/AssetTypes.h"
#include "SF/Maths/TRS.h"
#include <memory>
#include <variant>

namespace SF {


namespace AssetCommands
{
    struct Load
    {
        std::shared_ptr<PendingAsset> Pending; 
        std::optional<TRS>            DefaultTransform {};
        std::optional<Maths::Mat3>    VertexAxisCorrection   {};

    };

    struct LoadModel
    {
        std::shared_ptr<PendingAsset> Pending; 
        std::optional<TRS>            DefaultTransform {};
        std::optional<Maths::Mat3>    VertexAxisCorrection   {};

    };

    struct CreateModel
    {
        std::shared_ptr<PendingAsset> Pending; 
        Mesh                          ModelMesh;
        std::optional<Material>       ModelMaterial;
        std::optional<TRS>            DefaultTransform {};
        std::optional<Maths::Mat3>    VertexAxisCorrection   {};

    };

    struct LoadSkybox
    {
        std::shared_ptr<PendingAsset> Pending; 

    };

    struct Free
    {
        std::shared_ptr<PendingAsset> Pending;
    };
}

using AssetCommand = std::variant<
    AssetCommands::Load,
    AssetCommands::LoadModel,
    AssetCommands::CreateModel, 
    AssetCommands::LoadSkybox,
    AssetCommands::Free
>;

} // namespace SF
