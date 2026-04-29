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
        case VertexType::Full:     return "Engine/shaders/mesh.vert";
        case VertexType::Tangents: return "Engine/shaders/mesh.vert";
        case VertexType::Simple:   return "Engine/shaders/mesh.vert";
        default:                   return "Engine/shaders/mesh.vert";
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
        case MaterialType::PBR:     return "Engine/shaders/pbr.frag";
        case MaterialType::Texture: return "Engine/shaders/texture.frag";
        case MaterialType::Unlit:   return "Engine/shaders/unlit.frag";
        default:                    return "";
    }
}





