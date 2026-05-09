 #pragma once
#include "SF/Asset/AssetHandle.h"
#include <optional> 
#include "SF/Maths/Maths.h"
#include "SF/Maths/TRS.h"

namespace SF::Assets {

    struct ModelLoadOptions {
        std::optional<TRS>      DefaultTransform     {};
        std::optional<Maths::Mat3>  VertexAxisCorrection {};
    };

    AssetHandle LoadModel(const char* name, const char* path, ModelLoadOptions options = {});
}