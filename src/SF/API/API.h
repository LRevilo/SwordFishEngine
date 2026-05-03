#pragma once

namespace SF {

    struct SceneContext;
    struct PhysicsContext;
    namespace Renderer { struct UploadContext; }
    
    void InitAPI(SceneContext& scene, PhysicsContext& physics, Renderer::UploadContext& upload);
}