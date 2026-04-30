#pragma once
#include <RmlUi/Core/RenderInterface.h>

namespace SF {

namespace Renderer {
    struct UIRenderContext;
}
struct UIContext;
// ---------------------------------------------------------------------------
// RmlRenderInterface
// ---------------------------------------------------------------------------
// Implements the RmlUi RenderInterface contract only.
// All state and logic lives in UIRenderContext.
// This class stores nothing except a pointer to UIRenderContext.
// ---------------------------------------------------------------------------
class RmlRenderInterface : public Rml::RenderInterface {
public:
    RmlRenderInterface(UIContext& uiCtx, Renderer::UIRenderContext& renderCtx);

    Rml::CompiledGeometryHandle CompileGeometry(
        Rml::Span<const Rml::Vertex> vertices,
        Rml::Span<const int> indices) override;

    void RenderGeometry(
        Rml::CompiledGeometryHandle geometry,
        Rml::Vector2f translation,
        Rml::TextureHandle texture) override;

    void ReleaseGeometry(Rml::CompiledGeometryHandle geometry) override;

    Rml::TextureHandle LoadTexture(
        Rml::Vector2i& texture_dimensions,
        const Rml::String& source) override;

    Rml::TextureHandle GenerateTexture(
        Rml::Span<const Rml::byte> source,
        Rml::Vector2i source_dimensions) override;

    void ReleaseTexture(Rml::TextureHandle texture) override;

    void EnableScissorRegion(bool enable) override;
    void SetScissorRegion(Rml::Rectanglei region) override;
    void SetTransform(const Rml::Matrix4f* transform) override;

private:
    Renderer::UIRenderContext* UIRenderCtx = nullptr;     
    UIContext* UICtx = nullptr;
};

} // namespace SF
