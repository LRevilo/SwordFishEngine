#pragma once
#include <RmlUi/Core.h>
#include <atomic>


#include "SF/Input/Input.h"
#include "SF/Contexts/SceneContext.h"

namespace SF {


namespace Renderer {
    struct UIRenderContext;
    struct DeviceContext;
}
struct UIContext;

namespace UI {


    void Begin(UIContext& ctx, Renderer::UIRenderContext& renderCtx, UIData* data, int width, int height);
    void Update(UIContext& ctx, UIData* data, Input::LocalState& localInput);
    void End(UIContext& ctx, Renderer::UIRenderContext& renderCtx, UIData* data);

    void ProcessInput(UIContext& ctx, const Input::LocalState& localInput);
    void ReleaseAllInput(UIContext& ctx);
    void SetDimensions(UIContext& ctx,int width, int height);
    int  GetRmlModifierState(const Input::LocalState& localInput);
}

} // namespace SF
