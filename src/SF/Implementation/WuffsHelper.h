#pragma once
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct WuffsDecodeResult
{
    uint8_t* Data;
    int      Width;
    int      Height;
} WuffsDecodeResult;

WuffsDecodeResult WuffsDecode(const uint8_t* data, size_t size);
void              WuffsFree(WuffsDecodeResult* result);

#ifdef __cplusplus
}
#endif