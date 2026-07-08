 #pragma once
#include "SF/Asset/AssetHandle.h"
#include "SF/Maths/Maths.h"
#include "SF/Maths/TRS.h"

#include "SF/Geometry/GeometryTypes.h"
#include "SF/Material/MaterialTypes.h"

#include <optional> 
#include <string>
#include <filesystem>

namespace fs = std::filesystem;



namespace SF::Assets {

    struct ModelLoadOptions {
        std::optional<TRS>      DefaultTransform     {};
        std::optional<Maths::Mat3>  VertexAxisCorrection {};
    };
    AssetHandle LoadModel(const std::string& name, fs::path path, ModelLoadOptions options = {});  


    struct SkyboxLoadOptions {
        bool      SomeOption     {false} ;
    };
    AssetHandle LoadSkybox(const std::string& name, fs::path path, SkyboxLoadOptions options = {});   


    struct CreateModelOptions {
        std::optional<TRS>         DefaultTransform     {};
        std::optional<Maths::Mat3>  VertexAxisCorrection {};
    };
    AssetHandle CreateModel(const std::string& name, Mesh mesh, Material material, CreateModelOptions options = {});
}