
#include "Common.h"

struct SceneContext;
struct SceneData;

struct PhysicsContext;
struct PhysicsSnapshot;

namespace Renderer {struct UploadContext;}
namespace Input {struct LocalState;}

struct Camera;

namespace Scene {

    void BuildSceneObjects(SceneContext& scene, SceneData& sceneData);

    void ProcessAssetCommands(SceneContext& sceneCtx);

    void MarkInstanceTransformDirty(SceneContext& scene, uint32_t id);
    void MarkInstanceTransformDirtyRange(SceneContext& scene, uint32_t id, uint32_t count);
    void FlushDirtyInstanceTransforms(SceneContext& scene, SceneData& sceneData, PhysicsContext& physicsCtx);



    void MarkTransformDirty(SceneContext& scene, uint32_t id, uint32_t entityTransformID, uint32_t skinJointIndex = INVALID_ID); 
    void FlushDirtyTransforms(SceneContext& scene, SceneData& sceneData, PhysicsContext& physicsCtx); 

    void MarkMaterialDirty(SceneContext& scene, uint32_t id); 
    void FlushDirtyMaterials(SceneContext& scene, SceneData& sceneData);     

    void UpdatePendingComponents(SceneContext& sceneCtx);
    void ApplyPhysics(SceneContext& sceneCtx, PhysicsContext& physicsCtx);



    void Begin       (SceneContext& sceneCtx, SceneData& sceneData, PhysicsContext& physicsCtx, float deltaTime, double totalTime);
    void Update      (SceneContext& sceneCtx, SceneData& sceneData, PhysicsContext& physicsCtx,  Renderer::UploadContext& uploadCtx, float deltaTime);
    void PostUIUpdate(SceneContext& sceneCtx, SceneData& sceneData, const Input::LocalState& input, int width, int height);
    void End         (SceneContext& sceneCtx, SceneData& sceneData, PhysicsContext& physicsCtx);






    
       
}