// SceneObject.h
#pragma once
#include <cstdint>
#include "SF/Scene/ObjectHeader.h"

namespace SF {


struct SceneObject
{   
    // object header
    uint8_t  VertexType;
    uint8_t  MaterialType;
    uint8_t  PipelineFlags;
    uint8_t  RenderFlags;  

    
    uint32_t GeometryID;          
    uint32_t MaterialByteOffset;  // offset into gpu material buffer
    uint32_t TransformID;         // current node
    uint32_t SkinID;       


    // Packs the 4 header bytes into a single uint32_t
    uint32_t PackedHeader() const
    {
        return ObjectHeader::Pack(VertexType, MaterialType, PipelineFlags, RenderFlags);
    }

    // Pipeline ID — top 24 bits only, strips RenderFlags
    uint32_t PipelineID() const
    {
        return ObjectHeader::PipelineID(PackedHeader());
    }

    // Unpack a packed header back into a SceneObject's header fields
    static SceneObject FromPackedHeader(uint32_t header)
    {
        SceneObject obj{};
        obj.VertexType    = ObjectHeader::VertexType(header);
        obj.MaterialType  = ObjectHeader::MaterialType(header);
        obj.PipelineFlags = ObjectHeader::PipelineFlags(header);
        obj.RenderFlags   = ObjectHeader::RenderFlags(header);
        return obj;
    }
};

} // namespace SF
