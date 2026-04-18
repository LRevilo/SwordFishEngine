
#include "Common.h"

struct SceneContext;
struct SceneData;

namespace Scene {



    void BuildSceneObjects(SceneContext& scene, SceneData& sceneData);

    void ProcessAssetCommands(SceneContext& sceneCtx);
    void MarkTransformDirty(SceneContext& scene, uint32_t id, uint32_t entityTransformID, uint32_t skinJointIndex = INVALID_ID); 
    void FlushDirtyTransforms(SceneContext& scene, SceneData& sceneData); 

    void MarkMaterialDirty(SceneContext& scene, uint32_t id); 
    void FlushDirtyMaterials(SceneContext& scene, SceneData& sceneData);     

    void UpdatePendingComponents(SceneContext& sceneCtx);   
}