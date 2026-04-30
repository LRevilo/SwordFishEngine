#include "SF/UI/RmlRenderInterface.h"

#include <glm/gtc/matrix_transform.hpp>
#include <stb_image.h>
#include <cstring>           


#include "SF/Contexts/UIRenderContext.h"
#include "SF/Contexts/UIContext.h"

namespace SF {

RmlRenderInterface::RmlRenderInterface(UIContext& uiCtx, Renderer::UIRenderContext& renderCtx)
    : UICtx(&uiCtx), UIRenderCtx(&renderCtx)
{}

// ---------------------------------------------------------------------------
// Geometry
// ---------------------------------------------------------------------------

Rml::CompiledGeometryHandle RmlRenderInterface::CompileGeometry(
    Rml::Span<const Rml::Vertex> vertices, Rml::Span<const int> indices)
{
    size_t index = UIRenderCtx->GeometryManager.AcquireIndex();
    UIGeometryCommands::Create cmd;
    cmd.Index = index;
    cmd.Vertices.reserve (vertices.size()); 
    for (const auto& vert : vertices) {
        Renderer::UIVertex ui_vert;
        ui_vert.Position = { vert.position.x, vert.position.y };
        memcpy(ui_vert.Color, &vert.colour, 4);
        ui_vert._pad     = 0;
        ui_vert.TexCoord = { vert.tex_coord.x, vert.tex_coord.y };
        cmd.Vertices.push_back(ui_vert);
    }
    cmd.Indices.assign(indices.begin(), indices.end());
    UIRenderCtx->GeometryManager.AddCommand(UIGeometryCommand{ std::move(cmd) });
    return static_cast<Rml::CompiledGeometryHandle>(index + 1);
}

void RmlRenderInterface::ReleaseGeometry(Rml::CompiledGeometryHandle geometry)
{
    if (geometry == 0) return;
    UIGeometryCommands::Destroy cmd;
    cmd.Index = static_cast<size_t>(geometry) - 1;
    UIRenderCtx->GeometryManager.AddCommand(UIGeometryCommand{ std::move(cmd) });
}

void RmlRenderInterface::RenderGeometry(
    Rml::CompiledGeometryHandle geometry,
    Rml::Vector2f translation,
    Rml::TextureHandle texture)
{
    if (!UICtx->ActiveUIData || geometry == 0) return;

    UIElement element;
    element.Geometry       = geometry - 1;  // map to uirender thread manager index
    element.Texture        = texture  - 1 ;
    element.Transform      = Maths::Translate(UICtx->Transform,
                                Maths::Vec3(translation.x, translation.y, 0.0f));
    element.ScissorEnabled = UICtx->ScissorEnabled;
    element.ScissorRect    = UICtx->ScissorRect;

    UICtx->ActiveUIData->UIElements.push_back(std::move(element));
}

// ---------------------------------------------------------------------------
// Textures
// ---------------------------------------------------------------------------

Rml::TextureHandle RmlRenderInterface::LoadTexture(
    Rml::Vector2i& texture_dimensions, const Rml::String& source)
{
    int width, height, channels;
    unsigned char* pixels = stbi_load(source.c_str(), &width, &height, &channels, STBI_rgb_alpha);
    if (!pixels) return 0;

    size_t index = UIRenderCtx->TextureManager.AcquireIndex();
    texture_dimensions = { width, height };

    UITextureCommands::Create cmd;
    cmd.Index    = index;
    cmd.Width    = static_cast<uint32_t>(width);
    cmd.Height   = static_cast<uint32_t>(height);
    cmd.pRawData = pixels;
    UIRenderCtx->TextureManager.AddCommand(UITextureCommand{ std::move(cmd) });
    return static_cast<Rml::TextureHandle>(index + 1);
}

Rml::TextureHandle RmlRenderInterface::GenerateTexture(
    Rml::Span<const Rml::byte> source, Rml::Vector2i source_dimensions)
{
    size_t size = source.size();
    unsigned char* pixels = static_cast<unsigned char*>(malloc(size));
    if (!pixels) return 0;
    memcpy(pixels, source.data(), size);

    size_t index = UIRenderCtx->TextureManager.AcquireIndex();

    UITextureCommands::Create cmd;
    cmd.Index    = index;
    cmd.Width    = static_cast<uint32_t>(source_dimensions.x);
    cmd.Height   = static_cast<uint32_t>(source_dimensions.y);
    cmd.pRawData = pixels;
    UIRenderCtx->TextureManager.AddCommand(UITextureCommand{ std::move(cmd) });
    return static_cast<Rml::TextureHandle>(index + 1);
}

void RmlRenderInterface::ReleaseTexture(Rml::TextureHandle texture)
{
    if (texture == 0) return;

    UITextureCommands::Destroy cmd;
    cmd.Index = static_cast<size_t>(texture) - 1;
    UIRenderCtx->TextureManager.AddCommand(UITextureCommand{ std::move(cmd) });
}

// ---------------------------------------------------------------------------
// State
// ---------------------------------------------------------------------------

void RmlRenderInterface::EnableScissorRegion(bool enable) {
    UICtx->ScissorEnabled = enable;
}

void RmlRenderInterface::SetScissorRegion(Rml::Rectanglei region) {
    UICtx->ScissorRect.offset.x      = std::max(0, region.Left());
    UICtx->ScissorRect.offset.y      = std::max(0, region.Top());
    UICtx->ScissorRect.extent.width  = static_cast<uint32_t>(region.Width());
    UICtx->ScissorRect.extent.height = static_cast<uint32_t>(region.Height());
}


//void RmlRenderInterface::EnableScissorRegion(bool enable) {
//    UICtx->ScissorEnabled = enable;
//    if (!enable) {
//        UIScissorChange change;
//        change.ElementIndex = (uint32_t)UICtx->ActiveUIData->UIElements.size();
//        change.Scissor      = VkRect2D{ {0,0}, {(uint32_t)UICtx->Width, (uint32_t)UICtx->Height} };
//        UICtx->ActiveUIData->ScissorChanges.push_back(change);
//    }
//}
//
//void RmlRenderInterface::SetScissorRegion(Rml::Rectanglei region) {
//    UICtx->ScissorRect.offset.x      = std::max(0, region.Left());
//    UICtx->ScissorRect.offset.y      = std::max(0, region.Top());
//    UICtx->ScissorRect.extent.width  = static_cast<uint32_t>(region.Width());
//    UICtx->ScissorRect.extent.height = static_cast<uint32_t>(region.Height());
//    UIScissorChange change;
//    change.ElementIndex = (uint32_t)UICtx->ActiveUIData->UIElements.size();
//    change.Scissor      = UICtx->ScissorRect;
//    UICtx->ActiveUIData->ScissorChanges.push_back(change);
//}


void RmlRenderInterface::SetTransform(const Rml::Matrix4f* transform) {
    if (transform) {
        memcpy(&UICtx->Transform, transform->data(), sizeof(Maths::Mat4));
    } else {
        UICtx->Transform = Maths::Mat4(1.0f);
    }
}

} // namespace SF
