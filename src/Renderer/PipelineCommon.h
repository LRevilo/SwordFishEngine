// PipelineCommon.h
#pragma once
#include <cstdint>     
#include "ObjectHeader.h"
#include "GeometryTypes.h"
#include "MaterialTypes.h" 
#include "PipelineFlags.h"

struct PipelineInfo {
    uint64_t     Handle   = 0;
};   



inline const char* GetVertexDefine(VertexType type)
{
    switch (type)
    {
        case VertexType::Full:     return "VERTEX_FULL";
        case VertexType::Tangents: return "VERTEX_TANGENTS";
        case VertexType::Simple:   return "VERTEX_SIMPLE";
        default:                   return "";
    }
}

inline const char* GetVertexShader(VertexType type)
{
    switch (type)
    {
        case VertexType::Full:     return "shaders/mesh.vert";
        case VertexType::Tangents: return "shaders/mesh.vert";
        case VertexType::Simple:   return "shaders/mesh.vert";
        default:                   return "shaders/mesh.vert";
    }
}

inline const char* GetMaterialDefine(MaterialType material)
{
    switch (material)
    {
        case MaterialType::PBR:     return "MATERIAL_PBR";
        case MaterialType::Texture: return "MATERIAL_TEXTURE";
        case MaterialType::Unlit:   return "MATERIAL_UNLIT";
        default:                    return "";
    }
} 

inline const char* GetMaterialShader(MaterialType material)
{
    switch (material)
    {
        case MaterialType::PBR:     return "shaders/pbr.frag";
        case MaterialType::Texture: return "shaders/texture.frag";
        case MaterialType::Unlit:   return "shaders/unlit.frag";
        default:                    return "";
    }
}





