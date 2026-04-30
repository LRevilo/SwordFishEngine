#pragma once
#include <variant>
#include <memory>
#include "SF/Core/PooledResourceManager.h"
#include "SF/Maths/Maths.h"

namespace SF {

struct PendingAsset;

struct TRSNode
{
    Maths::Vec3 Translation {};
    Maths::Quat Rotation    {};
    Maths::Vec3 Scale       { 1.f, 1.f, 1.f };

   // Maths::Mat4 ToMatrix() const
   // {
   //     return Maths::Translate(Translation)
   //          * Maths::Rotate(Rotation)
   //          * Maths::Scale(Scale);
   // } 


    Maths::Mat4 ToMatrix() const
    {
        return Maths::Mat4FromTRS(Translation, Rotation, Scale);
    }
};

namespace TRSCommands
{
    struct Ready   { std::shared_ptr<PendingAsset> Pending; };
    struct Destroy { std::shared_ptr<PendingAsset> Pending; };
}

using TRSCommand = std::variant<TRSCommands::Ready, TRSCommands::Destroy>;
using TRSManager = PooledResourceManager<TRSCommand, TRSNode, 1'000'000, 1024>;
using TRSPacket  = TRSManager::CommandPacket;

namespace TRSCommands
{
    void ProcessCommands(TRSManager& manager);
}

} // namespace SF
