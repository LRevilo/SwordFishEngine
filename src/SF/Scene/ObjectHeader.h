// ObjectHeader.h
#pragma once
#include <cstdint>

namespace SF {

// Bit layout of the packed 32-bit object header / pipeline ID:
// [31:24] VertexType
// [23:16] MaterialType
// [15:8]  PipelineFlags  (DoubleSided, BlendMode etc)
// [7:0]   RenderFlags    (MainFrustum, ShadowFrustum etc) -- pipeline ID strips this

namespace ObjectHeader
{
    inline uint32_t Pack(uint8_t vertexType, uint8_t materialType, uint8_t pipelineFlags, uint8_t renderFlags)
    {
        return ((uint32_t)vertexType     << 24) |
               ((uint32_t)materialType  << 16) |
               ((uint32_t)pipelineFlags <<  8) |
               ((uint32_t)renderFlags);
    }

    inline uint32_t PipelineID(uint32_t header)    { return  header & 0xFFFFFF00; }
    inline uint8_t  VertexType(uint32_t header)    { return (header >> 24) & 0xFF; }
    inline uint8_t  MaterialType(uint32_t header)  { return (header >> 16) & 0xFF; }
    inline uint8_t  PipelineFlags(uint32_t header) { return (header >> 8)  & 0xFF; }
    inline uint8_t  RenderFlags(uint32_t header)   { return  header        & 0xFF; }
}

} // namespace SF
