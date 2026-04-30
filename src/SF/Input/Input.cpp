#include "SF/Input/Input.h"

namespace SF {

namespace Input {

    State::State() {
        for (uint32_t i = 0; i < SDL_SCANCODE_COUNT; ++i) {
            KeyDownPulses[i].store(0, std::memory_order_relaxed);
            KeyUpPulses[i].store(0, std::memory_order_relaxed);
        }
        for (uint32_t i = 0; i < 6; ++i) {
            MouseDownPulses[i].store(0, std::memory_order_relaxed);
            MouseUpPulses[i].store(0, std::memory_order_relaxed);
        }
        MouseX.store(0.0f, std::memory_order_relaxed);
        MouseY.store(0.0f, std::memory_order_relaxed);
        MouseXOdometer.store(0.0f, std::memory_order_relaxed);
        MouseYOdometer.store(0.0f, std::memory_order_relaxed);
        MouseWheelXOdometer.store(0.0f, std::memory_order_relaxed);
        MouseWheelYOdometer.store(0.0f, std::memory_order_relaxed);
    }

    LocalState::LocalState() {
        KeyDownDeltas.fill(0);
        KeyUpDeltas.fill(0);
        MouseDownDeltas.fill(0);
        MouseUpDeltas.fill(0);
        PrevKeyDowns.fill(0);
        PrevKeyUps.fill(0);
        PrevMouseDowns.fill(0);
        PrevMouseUps.fill(0);
        MouseX = 0.0f;
        MouseY = 0.0f;
        MouseXDelta = 0.0f;
        MouseYDelta = 0.0f;
        MouseWheelXDelta = 0.0f;  
        MouseWheelYDelta = 0.0f;
        PrevMouseXOd = 0.0f;
        PrevMouseYOd = 0.0f;
        PrevMouseWheelXOd = 0.0f;
        PrevMouseWheelYOd = 0.0f;
    }

    void RecordEvents(State& Shared,const SDL_Event& Event) {
        switch (Event.type) {
            case SDL_EVENT_KEY_DOWN: { 
                if (!Event.key.repeat) // ignore repeat events
                    Shared.KeyDownPulses[Event.key.scancode].fetch_add(1, std::memory_order_relaxed); 
                break;
            } 
            case SDL_EVENT_KEY_UP: { 
                Shared.KeyUpPulses[Event.key.scancode].fetch_add(1, std::memory_order_relaxed); 
                break;
            } 
            case SDL_EVENT_MOUSE_BUTTON_DOWN: { 
                if (Event.button.button < 6) { Shared.MouseDownPulses[Event.button.button].fetch_add(1, std::memory_order_relaxed); }   
                break; 
            } 
            case SDL_EVENT_MOUSE_BUTTON_UP: {
                if (Event.button.button < 6) { Shared.MouseUpPulses[Event.button.button].fetch_add(1, std::memory_order_relaxed); }
                break; 
            } 
            case SDL_EVENT_MOUSE_MOTION: {
                Shared.MouseX.store(Event.motion.x, std::memory_order_relaxed);
                Shared.MouseY.store(Event.motion.y, std::memory_order_relaxed);
                Shared.MouseXOdometer.store(Shared.MouseXOdometer.load(std::memory_order_relaxed) + Event.motion.xrel, std::memory_order_relaxed);
                Shared.MouseYOdometer.store(Shared.MouseYOdometer.load(std::memory_order_relaxed) + Event.motion.yrel, std::memory_order_relaxed);
            break; 
            } 
            case SDL_EVENT_MOUSE_WHEEL: {
                Shared.MouseWheelXOdometer.store(Shared.MouseWheelXOdometer.load(std::memory_order_relaxed) + Event.wheel.x, std::memory_order_relaxed);
                Shared.MouseWheelYOdometer.store(Shared.MouseWheelYOdometer.load(std::memory_order_relaxed) + Event.wheel.y, std::memory_order_relaxed);
            break; 
            } 
        }
    }

    void UpdateLocalState(LocalState& Local, State& Shared) {
        for (uint32_t i = 0; i < SDL_SCANCODE_COUNT; ++i) {
            uint32_t CurDown = Shared.KeyDownPulses[i].load(std::memory_order_relaxed);
            uint32_t CurUp = Shared.KeyUpPulses[i].load(std::memory_order_relaxed);
            Local.KeyDownDeltas[i] = CurDown - Local.PrevKeyDowns[i];
            Local.KeyUpDeltas[i] = CurUp - Local.PrevKeyUps[i];
            Local.PrevKeyDowns[i] = CurDown;
            Local.PrevKeyUps[i] = CurUp;
        }

        for (uint32_t i = 1; i < 6; ++i) {
            uint32_t CurMDown = Shared.MouseDownPulses[i].load(std::memory_order_relaxed);
            uint32_t CurMUp = Shared.MouseUpPulses[i].load(std::memory_order_relaxed);
            Local.MouseDownDeltas[i] = CurMDown - Local.PrevMouseDowns[i];
            Local.MouseUpDeltas[i] = CurMUp - Local.PrevMouseUps[i];
            Local.PrevMouseDowns[i] = CurMDown;
            Local.PrevMouseUps[i] = CurMUp;
        }

        Local.MouseX = Shared.MouseX.load(std::memory_order_relaxed);
        Local.MouseY = Shared.MouseY.load(std::memory_order_relaxed);

        float CurXOd = Shared.MouseXOdometer.load(std::memory_order_relaxed);
        float CurYOd = Shared.MouseYOdometer.load(std::memory_order_relaxed);
        float CurWheelXOd = Shared.MouseWheelXOdometer.load(std::memory_order_relaxed);
        float CurWheelYOd = Shared.MouseWheelYOdometer.load(std::memory_order_relaxed);  

        Local.MouseXDelta = CurXOd - Local.PrevMouseXOd;
        Local.MouseYDelta = CurYOd - Local.PrevMouseYOd;
        Local.MouseWheelXDelta = CurWheelXOd - Local.PrevMouseWheelXOd;
        Local.MouseWheelYDelta = CurWheelYOd - Local.PrevMouseWheelYOd;
        Local.PrevMouseXOd = CurXOd;
        Local.PrevMouseYOd = CurYOd;
        Local.PrevMouseWheelXOd = CurWheelXOd;   
        Local.PrevMouseWheelYOd = CurWheelYOd;
    }

    void UpdateLocalMouseState(LocalState& Local, State& Shared) {
        Local.MouseX = Shared.MouseX.load(std::memory_order_relaxed);
        Local.MouseY = Shared.MouseY.load(std::memory_order_relaxed);
        float CurXOd      = Shared.MouseXOdometer.load(std::memory_order_relaxed);
        float CurYOd      = Shared.MouseYOdometer.load(std::memory_order_relaxed);
        float CurWheelXOd = Shared.MouseWheelXOdometer.load(std::memory_order_relaxed);
        float CurWheelYOd = Shared.MouseWheelYOdometer.load(std::memory_order_relaxed);
        Local.MouseXDelta      += CurXOd      - Local.PrevMouseXOd;
        Local.MouseYDelta      += CurYOd      - Local.PrevMouseYOd;
        Local.MouseWheelXDelta += CurWheelXOd - Local.PrevMouseWheelXOd;
        Local.MouseWheelYDelta += CurWheelYOd - Local.PrevMouseWheelYOd;
        Local.PrevMouseXOd      = CurXOd;
        Local.PrevMouseYOd      = CurYOd;
        Local.PrevMouseWheelXOd = CurWheelXOd;
        Local.PrevMouseWheelYOd = CurWheelYOd;
    }

    bool IsKeyDown(const LocalState& Local, SDL_Scancode Code) {
        return (Local.PrevKeyDowns[Code] - Local.PrevKeyUps[Code]) > 0;
    }

    bool WasKeyPressed(const LocalState& Local, SDL_Scancode Code) {
        return Local.KeyDownDeltas[Code] > 0;
    }

    bool WasKeyReleased(const LocalState& Local, SDL_Scancode Code) {
        return Local.KeyUpDeltas[Code] > 0;
    }

    bool IsMouseDown(const LocalState& Local, uint8_t Button) {
        return (Local.PrevMouseDowns[Button] - Local.PrevMouseUps[Button]) > 0;
    }

    bool WasMouseButtonPressed(const LocalState& Local, uint8_t Button) {
        return Local.MouseDownDeltas[Button] > 0;
    } 

    bool WasMouseButtonReleased(const LocalState& Local, uint8_t Button) {
        return Local.MouseUpDeltas[Button] > 0;
    }

    Vec2 GetMousePos(const LocalState& Local) {
        return { Local.MouseX, Local.MouseY };
    }

    Vec2 GetMouseDelta(const LocalState& Local) {
        return { Local.MouseXDelta, Local.MouseYDelta };
    }

    Vec2 GetMouseWheelDelta(const LocalState& Local) {
        return { Local.MouseWheelXDelta, Local.MouseWheelYDelta };
    }
} // namespace Input

} // namespace SF
