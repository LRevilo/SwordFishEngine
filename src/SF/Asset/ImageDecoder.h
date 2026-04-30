#pragma once
#include "SF/Implementation/WuffsHelper.h"
#include "jpeglib.h"
#include <stb_image.h>
#include "SF/Core/Log.h"

namespace SF {
    
struct DecodedImage {
    uint8_t* Data     { nullptr };
    int      Width    { 0 };
    int      Height   { 0 };
    int      Channels { 4 };        // always 4 (RGBA) with current decoders
    size_t   Size()  const { return Width * Height * Channels; }
};

inline bool IsPNG(const uint8_t* data, size_t size) {
    return size >= 4 &&
           data[0] == 0x89 &&
           data[1] == 0x50 && // 'P'
           data[2] == 0x4E && // 'N'
           data[3] == 0x47;   // 'G'
}
inline bool IsJPEG(const uint8_t* data, size_t size) {
    return size >= 3 &&
           data[0] == 0xFF &&
           data[1] == 0xD8 &&
           data[2] == 0xFF;
}
   
   
   
inline DecodedImage WuffsDecodeImage(const uint8_t* data, size_t size) {
    WuffsDecodeResult wuffsResult = WuffsDecode(data, size);
    DecodedImage result;
    result.Data   = wuffsResult.Data;
    result.Width  = wuffsResult.Width;
    result.Height = wuffsResult.Height;
    return result;
}
inline DecodedImage JpegDecodeImage(const uint8_t* data, size_t size) {
    DecodedImage result;
       
    jpeg_decompress_struct cinfo;
    jpeg_error_mgr jerr;
       
    cinfo.err = jpeg_std_error(&jerr);
    jpeg_create_decompress(&cinfo);
    jpeg_mem_src(&cinfo, data, static_cast<unsigned long>(size));
       
    if (jpeg_read_header(&cinfo, TRUE) != JPEG_HEADER_OK)
    {
        LOG_ERROR("[GltfLoader] Failed to read JPEG header");
        jpeg_destroy_decompress(&cinfo);
        return result;
    }
       
    cinfo.out_color_space = JCS_EXT_RGBA;
    jpeg_start_decompress(&cinfo);
       
    result.Width  = cinfo.output_width;
    result.Height = cinfo.output_height;
    result.Data   = (uint8_t*)malloc(result.Width * result.Height * 4);
       
    while (cinfo.output_scanline < cinfo.output_height)
    {
        uint8_t* row = result.Data + cinfo.output_scanline * result.Width * 4;
        jpeg_read_scanlines(&cinfo, &row, 1);
    }
       
    jpeg_finish_decompress(&cinfo);
    jpeg_destroy_decompress(&cinfo);
       
    return result;
}

inline DecodedImage DecodeImage(const fastgltf::Asset& asset, size_t textureIndex) {
    DecodedImage result;
    if (!asset.textures[textureIndex].imageIndex.has_value()) return result;   
    
    int channels;
    auto& gltfImage = asset.images[asset.textures[textureIndex].imageIndex.value()];
    auto& data      = gltfImage.data;
       
    // Resolve raw bytes from whatever source
    const uint8_t*       bytes    = nullptr;
    size_t               size     = 0;
    std::vector<uint8_t> fileData; // owning buffer for URI branch
       
    if (auto* source = std::get_if<fastgltf::sources::URI>(&data))
    {
        std::string path(source->uri.path());
        FILE* f = fopen(path.c_str(), "rb");
        if (!f) { LOG_ERROR("[GltfLoader] Failed to open texture: {}", path); return result; }
        fseek(f, 0, SEEK_END);
        size = ftell(f);
        fseek(f, 0, SEEK_SET);
        fileData.resize(size);
        fread(fileData.data(), 1, size, f);
        fclose(f);
        bytes = fileData.data();
    }
    else if (auto* source = std::get_if<fastgltf::sources::Array>(&data))
    {
        bytes = reinterpret_cast<const uint8_t*>(source->bytes.data());
        size  = source->bytes.size();
    }
    else if (auto* source = std::get_if<fastgltf::sources::BufferView>(&data))
    {
        auto& bufferView = asset.bufferViews[source->bufferViewIndex];
        auto& buffer     = asset.buffers[bufferView.bufferIndex];
        auto& bufferData = std::get<fastgltf::sources::Array>(buffer.data);
        bytes = reinterpret_cast<const uint8_t*>(bufferData.bytes.data() + bufferView.byteOffset);
        size  = bufferView.byteLength;
    }
       
    if (!bytes) { LOG_ERROR("[GltfLoader] Failed to resolve texture data"); return result; }
       
    // Decode
    if (IsPNG(bytes, size))       { result = WuffsDecodeImage(bytes, size);}
    else if (IsJPEG(bytes, size)) { result = JpegDecodeImage(bytes, size);}
    else {
        result.Data = stbi_load_from_memory(bytes, static_cast<int>(size),
            &result.Width, &result.Height, &channels, STBI_rgb_alpha);
        if (!result.Data) LOG_ERROR("[GltfLoader] Failed to decode texture");
    }
       
    return result;
}

} // namespace SF
