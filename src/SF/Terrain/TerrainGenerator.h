#pragma once
#include "SF/Terrain/Heightmap.h"
#include "SF/Geometry/GeometryTypes.h"
namespace SF 
{

namespace Renderer {
    struct UploadContext;
    struct DeviceContext;
    struct RenderContext;
}                        
struct SceneContext;

Mesh GenerateHeightMapMesh(Heightmap& heightmap);




}