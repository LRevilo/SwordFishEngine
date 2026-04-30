#include "SF/UI/UI.h"
#include "SF/UI/UIListeners.h"

#include <cstdio>
#include <RmlUi/Core/DataModelHandle.h>
#include <RmlUi/Core/ElementDocument.h>
#include <RmlUi/Config/Config.h>

#include "SF/Core/Log.h"
#include "SF/Contexts/UIRenderContext.h"
#include "SF/Contexts/DeviceContext.h" 


#include "SF/UI/EntityViewer/EntityViewerModel.h"

#include "SF/UI/Elements/ElementRegistry.h"
#include "SF/Contexts/UIContext.h"

#include "SF/UI/UIInputUtils.h" 

namespace SF {

namespace UI {

    void Begin(UIContext& ctx, Renderer::UIRenderContext& renderCtx, UIData* data, int width, int height) {
        if (!data) return;
        SetDimensions(ctx, width, height);

        // Set this for the interface to class to know what to write to
        ctx.ActiveUIData = data;
        data->UIElements.clear();  


        ctx.RenderInterface->EnableScissorRegion(false);
        ctx.RenderInterface->SetScissorRegion(Rml::Rectanglei::FromPositionSize({0, 0}, {width, height}));
        Renderer::UI::PopRecycles(renderCtx);   

    }

    void Update(UIContext& ctx, UIData* data, Input::LocalState& localInput) {   

        if (!ctx.RmlContext) return;
        ctx.Documents.ProcessReloads(ctx.RmlContext);

        if (ctx.bProcessInputs) {UI::ProcessInput(ctx, localInput);}

        ctx.RmlContext->Update();

    }

    void End(UIContext& ctx, Renderer::UIRenderContext& renderCtx, UIData* data) {
        if (!ctx.RmlContext) return;
        ctx.RmlContext->Render();
        Renderer::UI::CommitCommands(renderCtx, data); 

    }




    void SetDimensions(UIContext& ctx, int width, int height) {
        if (!ctx.RmlContext) return;
        Rml::Vector2i current = ctx.RmlContext->GetDimensions();
        if (current.x == width && current.y == height) return;
        ctx.RmlContext->SetDimensions(Rml::Vector2i(width, height));
        ctx.Documents.ClampAllWindows(ctx.RmlContext);

    }                                                                                                                     

    void ProcessInput(UIContext& ctx,const Input::LocalState& localInput) {
        if (!ctx.RmlContext) return;
        int modifiers = GetRmlModifierState(localInput);
  
        if (Input::WasMouseButtonPressed(localInput, SDL_BUTTON_LEFT))   ctx.RmlContext->ProcessMouseButtonDown(0, modifiers);
        if (Input::WasMouseButtonPressed(localInput, SDL_BUTTON_RIGHT))  ctx.RmlContext->ProcessMouseButtonDown(1, modifiers);
        if (Input::WasMouseButtonPressed(localInput, SDL_BUTTON_MIDDLE)) ctx.RmlContext->ProcessMouseButtonDown(2, modifiers);
        if (Input::WasMouseButtonPressed(localInput, SDL_BUTTON_X1))     ctx.RmlContext->ProcessMouseButtonDown(3, modifiers);
        if (Input::WasMouseButtonPressed(localInput, SDL_BUTTON_X2))     ctx.RmlContext->ProcessMouseButtonDown(4, modifiers); 


        ctx.RmlContext->ProcessMouseMove(static_cast<int>(localInput.MouseX), static_cast<int>(localInput.MouseY), modifiers);

        if (Input::WasMouseButtonReleased(localInput, SDL_BUTTON_LEFT))   ctx.RmlContext->ProcessMouseButtonUp(0, modifiers);
        if (Input::WasMouseButtonReleased(localInput, SDL_BUTTON_RIGHT))  ctx.RmlContext->ProcessMouseButtonUp(1, modifiers);
        if (Input::WasMouseButtonReleased(localInput, SDL_BUTTON_MIDDLE)) ctx.RmlContext->ProcessMouseButtonUp(2, modifiers);
        if (Input::WasMouseButtonReleased(localInput, SDL_BUTTON_X1))     ctx.RmlContext->ProcessMouseButtonUp(3, modifiers);
        if (Input::WasMouseButtonReleased(localInput, SDL_BUTTON_X2))     ctx.RmlContext->ProcessMouseButtonUp(4, modifiers); 


        if (localInput.MouseWheelYDelta != 0.0f)
            ctx.RmlContext->ProcessMouseWheel(static_cast<int>(-localInput.MouseWheelYDelta), modifiers);

        for (int i = 0; i < SDL_SCANCODE_COUNT; ++i) {
            SDL_Scancode code = static_cast<SDL_Scancode>(i);
            if (Input::WasKeyPressed(localInput, code))  ctx.RmlContext->ProcessKeyDown(SDLToRmlKey(code), modifiers);
            if (Input::WasKeyReleased(localInput, code)) ctx.RmlContext->ProcessKeyUp(SDLToRmlKey(code), modifiers);
        }
    }    

    void ReleaseAllInput(UIContext& ctx) {
        if (!ctx.RmlContext) return;
        for (int i = 0; i < 5; ++i)
            ctx.RmlContext->ProcessMouseButtonUp(i, 0);
        ctx.RmlContext->ProcessMouseLeave();
        for (int i = 0; i < SDL_SCANCODE_COUNT; ++i)
        ctx.RmlContext->ProcessKeyUp(SDLToRmlKey(static_cast<SDL_Scancode>(i)), 0);
    }    

    int GetRmlModifierState(const Input::LocalState& localInput) {
        int modifiers = 0;
        if (Input::IsKeyDown(localInput, SDL_SCANCODE_LSHIFT) || Input::IsKeyDown(localInput, SDL_SCANCODE_RSHIFT))
            modifiers |= Rml::Input::KM_SHIFT;
        if (Input::IsKeyDown(localInput, SDL_SCANCODE_LCTRL) || Input::IsKeyDown(localInput, SDL_SCANCODE_RCTRL))
            modifiers |= Rml::Input::KM_CTRL;
        if (Input::IsKeyDown(localInput, SDL_SCANCODE_LALT) || Input::IsKeyDown(localInput, SDL_SCANCODE_RALT))
            modifiers |= Rml::Input::KM_ALT;
        return modifiers;
    }



} // namespace UI

} // namespace SF
