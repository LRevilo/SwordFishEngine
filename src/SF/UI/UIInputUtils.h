#pragma once
#include <SDL3/SDL.h>
#include <RmlUi/Core/Input.h>

namespace SF {

namespace {   

    int SDLToRmlButton(int sdl_button) {
        switch (sdl_button) {
            case SDL_BUTTON_LEFT:   return 0;
            case SDL_BUTTON_MIDDLE: return 1;
            case SDL_BUTTON_RIGHT:  return 2;
            case SDL_BUTTON_X1:     return 3;
            case SDL_BUTTON_X2:     return 4;
            default:                return -1;
        }
    } 


    Rml::Input::KeyIdentifier SDLToRmlKey(SDL_Scancode code) {
        switch (code) {
            case SDL_SCANCODE_A:           return Rml::Input::KI_A;
            case SDL_SCANCODE_B:           return Rml::Input::KI_B;
            case SDL_SCANCODE_C:           return Rml::Input::KI_C;
            case SDL_SCANCODE_D:           return Rml::Input::KI_D;
            case SDL_SCANCODE_E:           return Rml::Input::KI_E;
            case SDL_SCANCODE_F:           return Rml::Input::KI_F;
            case SDL_SCANCODE_G:           return Rml::Input::KI_G;
            case SDL_SCANCODE_H:           return Rml::Input::KI_H;
            case SDL_SCANCODE_I:           return Rml::Input::KI_I;
            case SDL_SCANCODE_J:           return Rml::Input::KI_J;
            case SDL_SCANCODE_K:           return Rml::Input::KI_K;
            case SDL_SCANCODE_L:           return Rml::Input::KI_L;
            case SDL_SCANCODE_M:           return Rml::Input::KI_M;
            case SDL_SCANCODE_N:           return Rml::Input::KI_N;
            case SDL_SCANCODE_O:           return Rml::Input::KI_O;
            case SDL_SCANCODE_P:           return Rml::Input::KI_P;
            case SDL_SCANCODE_Q:           return Rml::Input::KI_Q;
            case SDL_SCANCODE_R:           return Rml::Input::KI_R;
            case SDL_SCANCODE_S:           return Rml::Input::KI_S;
            case SDL_SCANCODE_T:           return Rml::Input::KI_T;
            case SDL_SCANCODE_U:           return Rml::Input::KI_U;
            case SDL_SCANCODE_V:           return Rml::Input::KI_V;
            case SDL_SCANCODE_W:           return Rml::Input::KI_W;
            case SDL_SCANCODE_X:           return Rml::Input::KI_X;
            case SDL_SCANCODE_Y:           return Rml::Input::KI_Y;
            case SDL_SCANCODE_Z:           return Rml::Input::KI_Z;
            case SDL_SCANCODE_1:           return Rml::Input::KI_1;
            case SDL_SCANCODE_2:           return Rml::Input::KI_2;
            case SDL_SCANCODE_3:           return Rml::Input::KI_3;
            case SDL_SCANCODE_4:           return Rml::Input::KI_4;
            case SDL_SCANCODE_5:           return Rml::Input::KI_5;
            case SDL_SCANCODE_6:           return Rml::Input::KI_6;
            case SDL_SCANCODE_7:           return Rml::Input::KI_7;
            case SDL_SCANCODE_8:           return Rml::Input::KI_8;
            case SDL_SCANCODE_9:           return Rml::Input::KI_9;
            case SDL_SCANCODE_0:           return Rml::Input::KI_0;
            case SDL_SCANCODE_RETURN:      return Rml::Input::KI_RETURN;
            case SDL_SCANCODE_ESCAPE:      return Rml::Input::KI_ESCAPE;
            case SDL_SCANCODE_BACKSPACE:   return Rml::Input::KI_BACK;
            case SDL_SCANCODE_TAB:         return Rml::Input::KI_TAB;
            case SDL_SCANCODE_SPACE:       return Rml::Input::KI_SPACE;
            case SDL_SCANCODE_F1:          return Rml::Input::KI_F1;
            case SDL_SCANCODE_F2:          return Rml::Input::KI_F2;
            case SDL_SCANCODE_F3:          return Rml::Input::KI_F3;
            case SDL_SCANCODE_F4:          return Rml::Input::KI_F4;
            case SDL_SCANCODE_F5:          return Rml::Input::KI_F5;
            case SDL_SCANCODE_F6:          return Rml::Input::KI_F6;
            case SDL_SCANCODE_F7:          return Rml::Input::KI_F7;
            case SDL_SCANCODE_F8:          return Rml::Input::KI_F8;
            case SDL_SCANCODE_F9:          return Rml::Input::KI_F9;
            case SDL_SCANCODE_F10:         return Rml::Input::KI_F10;
            case SDL_SCANCODE_F11:         return Rml::Input::KI_F11;
            case SDL_SCANCODE_F12:         return Rml::Input::KI_F12;
            case SDL_SCANCODE_LCTRL:       return Rml::Input::KI_LCONTROL;
            case SDL_SCANCODE_RCTRL:       return Rml::Input::KI_RCONTROL;
            case SDL_SCANCODE_LSHIFT:      return Rml::Input::KI_LSHIFT;
            case SDL_SCANCODE_RSHIFT:      return Rml::Input::KI_RSHIFT;
            case SDL_SCANCODE_LALT:        return Rml::Input::KI_LMENU;
            case SDL_SCANCODE_RALT:        return Rml::Input::KI_RMENU;
            case SDL_SCANCODE_INSERT:      return Rml::Input::KI_INSERT;
            case SDL_SCANCODE_HOME:        return Rml::Input::KI_HOME;
            case SDL_SCANCODE_PAGEUP:      return Rml::Input::KI_PRIOR;
            case SDL_SCANCODE_DELETE:      return Rml::Input::KI_DELETE;
            case SDL_SCANCODE_END:         return Rml::Input::KI_END;
            case SDL_SCANCODE_PAGEDOWN:    return Rml::Input::KI_NEXT;
            case SDL_SCANCODE_RIGHT:       return Rml::Input::KI_RIGHT;
            case SDL_SCANCODE_LEFT:        return Rml::Input::KI_LEFT;
            case SDL_SCANCODE_DOWN:        return Rml::Input::KI_DOWN;
            case SDL_SCANCODE_UP:          return Rml::Input::KI_UP;
            case SDL_SCANCODE_KP_0:        return Rml::Input::KI_NUMPAD0;
            case SDL_SCANCODE_KP_1:        return Rml::Input::KI_NUMPAD1;
            case SDL_SCANCODE_KP_2:        return Rml::Input::KI_NUMPAD2;
            case SDL_SCANCODE_KP_3:        return Rml::Input::KI_NUMPAD3;
            case SDL_SCANCODE_KP_4:        return Rml::Input::KI_NUMPAD4;
            case SDL_SCANCODE_KP_5:        return Rml::Input::KI_NUMPAD5;
            case SDL_SCANCODE_KP_6:        return Rml::Input::KI_NUMPAD6;
            case SDL_SCANCODE_KP_7:        return Rml::Input::KI_NUMPAD7;
            case SDL_SCANCODE_KP_8:        return Rml::Input::KI_NUMPAD8;
            case SDL_SCANCODE_KP_9:        return Rml::Input::KI_NUMPAD9;
            case SDL_SCANCODE_KP_DIVIDE:   return Rml::Input::KI_DIVIDE;
            case SDL_SCANCODE_KP_MULTIPLY: return Rml::Input::KI_MULTIPLY;
            case SDL_SCANCODE_KP_MINUS:    return Rml::Input::KI_SUBTRACT;
            case SDL_SCANCODE_KP_PLUS:     return Rml::Input::KI_ADD;
            case SDL_SCANCODE_KP_ENTER:    return Rml::Input::KI_NUMPADENTER;
            case SDL_SCANCODE_KP_DECIMAL:  return Rml::Input::KI_DECIMAL;
            default: return Rml::Input::KI_UNKNOWN;
        } 
    }
}



} // namespace SF
