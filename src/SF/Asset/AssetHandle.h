#pragma once
#include <cstddef>
#include <cstdint>
#include <string>

namespace SF {

class AssetManager;
struct Asset;

struct AssetHandle
{
    AssetManager* Manager    { nullptr };
    size_t        Index      { SIZE_MAX };
    uint32_t      Generation { 0 };

    bool IsValid() const;
    bool IsReady() const;
    std::string Name() const;
    explicit operator bool() const;
    Asset& operator*()  const;
    Asset* operator->() const;
};

} // namespace SF