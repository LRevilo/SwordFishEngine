#pragma once
#include <glm/glm.hpp>
#include <cstdint>
#include "PoolSpan.h"   

#include "MaterialPBR.h"
#include "MaterialTexture.h"
#include "MaterialUnlit.h"





using MaterialData = std::variant<
    MaterialPBR, 
    MaterialTexture, 
    MaterialUnlit
>;  


struct MaterialInstance
{
    MaterialData       Data;  // variant
    PoolSpan<uint32_t> ByteSpan; // byte offset and size in GPU buffer
};    
 

enum class MaterialType : uint32_t
{   
    None,
    PBR,     
    Texture, 
    Unlit,   
    Count
};

inline MaterialType GetMaterialType(const MaterialData& data)
{
    return std::visit([](auto& mat) {
        using T = std::decay_t<decltype(mat)>;
        if constexpr (std::is_same_v<T, MaterialPBR>)     return MaterialType::PBR;
        if constexpr (std::is_same_v<T, MaterialTexture>) return MaterialType::Texture;
        if constexpr (std::is_same_v<T, MaterialUnlit>)   return MaterialType::Unlit;
    }, data);
}