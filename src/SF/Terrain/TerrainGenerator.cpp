#include "SF/Terrain/TerrainGenerator.h"
#include "SF/Asset/AssetTypes.h"
namespace SF {

Mesh GenerateHeightMapMesh(Heightmap& heightmap) {
    auto size = heightmap.Size(); 
    Mesh heightmap_mesh;

    heightmap_mesh.Vertices.VertexID = VertexType::Simple;
    auto& vertices = heightmap_mesh.Vertices.Data.emplace<std::vector<VertexSimple>>();
    vertices.reserve(size * size);

    // build vertices (no scaling yet)
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            VertexSimple v;
            Maths::Vec4 h = heightmap.Get(x,y);
            v.position = {h[0], (float)x, (float)y};
            v.normal   = {-h[1], -h[2], 1}; 
            v.uv0x     = (float)x/(size-1);
            v.uv0y     = (float)y/(size-1);
        }
    }


    // Build indices for the grid (two triangles per quad)
    auto& indices = heightmap_mesh.Indices;
    indices.reserve((size - 1) * (size - 1) * 6);

    for (int y = 0; y < size - 1; y++) {
        for (int x = 0; x < size - 1; x++) {
            uint32_t i0 = y * size + x;
            uint32_t i1 = y * size + (x + 1);
            uint32_t i2 = (y + 1) * size + x;
            uint32_t i3 = (y + 1) * size + (x + 1);

            indices.push_back(i0);
            indices.push_back(i2);
            indices.push_back(i1);

            indices.push_back(i1);
            indices.push_back(i2);
            indices.push_back(i3);
        }
    }

    return heightmap_mesh;
}   

    
}