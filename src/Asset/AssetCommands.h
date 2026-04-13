#pragma once
#include "AssetTypes.h"
#include <memory>
#include <variant>


namespace AssetCommands
{
    struct Load
    {
        std::shared_ptr<PendingAsset> Pending; 
        Maths::Mat3                     AxisCorrection = Maths::Mat3(1.0f); // identity = no correction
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