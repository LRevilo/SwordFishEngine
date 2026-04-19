
#include "Common.h"

struct SceneContext;
struct SceneData;

namespace Renderer {struct UploadContext;}
namespace Input {struct LocalState;}

struct Camera;

namespace Scene {

    void BuildSceneObjects(SceneContext& scene, SceneData& sceneData);

    void ProcessAssetCommands(SceneContext& sceneCtx);
    void MarkTransformDirty(SceneContext& scene, uint32_t id, uint32_t entityTransformID, uint32_t skinJointIndex = INVALID_ID); 
    void FlushDirtyTransforms(SceneContext& scene, SceneData& sceneData); 

    void MarkMaterialDirty(SceneContext& scene, uint32_t id); 
    void FlushDirtyMaterials(SceneContext& scene, SceneData& sceneData);     

    void UpdatePendingComponents(SceneContext& sceneCtx);




    void Begin       (SceneContext& sceneCtx, SceneData& sceneData, float deltaTime, double totalTime);
    void Update      (SceneContext& sceneCtx, SceneData& sceneData, Renderer::UploadContext& uploadCtx, float deltaTime);
    void PostUIUpdate(SceneContext& sceneCtx, SceneData& sceneData, Camera& camera, const Input::LocalState& input, bool bFreeCam, int width, int height);
    void End         (SceneContext& sceneCtx, SceneData& sceneData);






    
       
}