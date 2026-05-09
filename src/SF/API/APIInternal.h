// SF/API/APIInternal.h - never included by consumers
#pragma once
#include "SF/Contexts/SceneContext.h"
#include "SF/Contexts/PhysicsContext.h"
#include "SF/Contexts/UploadContext.h"

namespace SF::Internal {
    extern SceneContext*            Scene;
    extern PhysicsContext*          Physics;
    extern Renderer::UploadContext* Upload; 

    void InitAPI(SceneContext& scene, PhysicsContext& physics, Renderer::UploadContext& upload);
}