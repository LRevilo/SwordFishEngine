#pragma once
#include "Maths.h"
#include <cstdint>
#include "PoolSpan.h"   

#include "MaterialVariant.h"

#include "MaterialPBR.h"
#include "MaterialTexture.h"
#include "MaterialUnlit.h"

#include <concepts>


// used to apply texture id 'offsets' when loading textures
// Concept, so that not every material struct needs to define
// a function if not needed.
template<typename T>
concept HasTextureIDs = requires(T t, uint32_t offset) {
    t.OffsetTextureIDs(offset);
};


enum class MaterialType : uint8_t
{   
    Unlit,   
    Texture, 
    PBR,     
    Count
};

using Material = MaterialVariant <
    MaterialEntry<MaterialUnlit,   MaterialType::Unlit>,
    MaterialEntry<MaterialTexture, MaterialType::Texture>,
    MaterialEntry<MaterialPBR,     MaterialType::PBR>
>;

// Raw bytes the same size as the max Material internal 'data' size.
// Use to send to the render thread and gpu
struct alignas(Material::DATA_ALIGNMENT) MaterialBytes
{
    uint8_t Data[Material::DATA_SIZE];
};

struct MaterialInstance
{
    Material           Data;     // variant
    PoolSpan<uint32_t> ByteSpan; // byte offset and size in GPU buffer
};    

inline MaterialType GetMaterialType(const Material& material)
{
    return (MaterialType)material.Type();
}