#pragma once
#include "AssetTypes.h"
#include <memory>
#include <variant>


namespace AssetCommands
{
    struct Load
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
    AssetCommands::Free
>;