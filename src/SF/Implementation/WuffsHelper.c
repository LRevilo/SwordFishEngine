#define WUFFS_IMPLEMENTATION
#include "wuffs-unsupported-snapshot.c"
#include "SF/Implementation/WuffsHelper.h"

WuffsDecodeResult WuffsDecode(const uint8_t* data, size_t size)
{
    WuffsDecodeResult result = { NULL, 0, 0 };

    // Set up source buffer
    wuffs_base__io_buffer src = wuffs_base__ptr_u8__reader((uint8_t*)data, size, true);

    // Allocate decoder
    wuffs_png__decoder* dec = wuffs_png__decoder__alloc();
    if (!dec) return result;

    // Decode image config to get width/height
    wuffs_base__image_config ic;
    wuffs_base__status status = wuffs_png__decoder__decode_image_config(dec, &ic, &src);
    if (status.repr != NULL) { free(dec); return result; }

    uint32_t width  = wuffs_base__pixel_config__width(&ic.pixcfg);
    uint32_t height = wuffs_base__pixel_config__height(&ic.pixcfg);

    // Override pixel format to RGBA
    wuffs_base__pixel_config__set(&ic.pixcfg,
        WUFFS_BASE__PIXEL_FORMAT__RGBA_NONPREMUL,
        WUFFS_BASE__PIXEL_SUBSAMPLING__NONE,
        width, height);

    // Allocate pixel buffer
    uint8_t* pixels = (uint8_t*)malloc(width * height * 4);
    if (!pixels) { free(dec); return result; }

    wuffs_base__pixel_buffer pb;
    status = wuffs_base__pixel_buffer__set_from_slice(&pb, &ic.pixcfg,
        wuffs_base__make_slice_u8(pixels, width * height * 4));
    if (status.repr != NULL) { free(pixels); free(dec); return result; }

    // Allocate work buffer
    wuffs_base__range_ii_u64 workbuf_len = wuffs_png__decoder__workbuf_len(dec);
    uint8_t* workbuf_ptr = (uint8_t*)malloc(workbuf_len.max_incl);
    if (!workbuf_ptr) { free(pixels); free(dec); return result; }

    // Decode frame
    status = wuffs_png__decoder__decode_frame(dec, &pb, &src,
        WUFFS_BASE__PIXEL_BLEND__SRC,
        wuffs_base__make_slice_u8(workbuf_ptr, workbuf_len.max_incl),
        NULL);

    free(workbuf_ptr);
    free(dec);

    if (status.repr != NULL) { free(pixels); return result; }

    result.Data   = pixels;
    result.Width  = (int)width;
    result.Height = (int)height;
    return result;
}

void WuffsFree(WuffsDecodeResult* result)
{
    free(result->Data);
    result->Data = NULL;
}