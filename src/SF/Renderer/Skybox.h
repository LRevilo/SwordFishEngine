#pragma once
#include <vector>
#include <string>
#include <stdexcept> 
#include <filesystem>

#include "tinyexr.h"

namespace fs = std::filesystem;

namespace SF {
struct SkyboxData {
    std::vector<float> pixels; // RGBA32F
    int width, height;
};

SkyboxData LoadSkyboxEXR(fs::path path) {
    float* out = nullptr;
    int width, height;
    const char* err = nullptr;

    int ret = LoadEXR(&out, &width, &height, path.string().c_str(), &err);
    if (ret != TINYEXR_SUCCESS) {
        std::string msg = err ? err : "unknown error";
        FreeEXRErrorMessage(err);
        // TODO: better error handling?
        throw std::runtime_error("Failed to load EXR: " + msg);
    }

    SkyboxData data;
    data.width = width;
    data.height = height;
    data.pixels.assign(out, out + width * height * 4);
    free(out);
    return data;
} 

}