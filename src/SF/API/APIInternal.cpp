#include "SF/API/APIInternal.h"
#include "SF/Contexts/SceneContext.h"
#include "SF/Contexts/PhysicsContext.h"
#include "SF/Contexts/UploadContext.h"

namespace SF {
namespace Internal {
    SceneContext*            Scene   = nullptr;
    PhysicsContext*          Physics = nullptr;
    Renderer::UploadContext* Upload  = nullptr;


void InitAPI(SceneContext& scene, PhysicsContext& physics, Renderer::UploadContext& upload)
{
    Internal::Scene   = &scene;
    Internal::Physics = &physics;
    Internal::Upload  = &upload;
} 

}
}