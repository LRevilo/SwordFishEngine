#pragma once
#include "SF/Asset/AssetTypes.h"
#include <memory>
#include <variant>

namespace SF {


namespace AssetCommands
{
    struct Load
    {
        std::shared_ptr<PendingAsset> Pending; 
        std::optional<TRSNode>        DefaultTransform {};
        std::optional<Maths::Mat3>    VertexAxisCorrection   {};

    };

    struct Free
    {
        std::shared_ptr<PendingAsset> Pending;
    };
}

using AssetCommand = std::variant<
    AssetCommands::Load, 
    AssetCommands::Free
>;

} // namespace SF
