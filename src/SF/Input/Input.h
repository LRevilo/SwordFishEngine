#pragma once 
#include <SDL3/SDL.h>
#include <array>
#include <atomic> 

namespace SF {

namespace Input {  

    struct Vec2 {
        float X;
        float Y;

        // Templated conversion operator
        // This allows: Maths::Vec2 p = GetMousePos(Local); 
        // without Input.h needing to know what a Maths::Vec2 is.
        template <typename T>
        operator T() const {
            return T{ X, Y };
        }
    };

    struct State {
        std::array<std::atomic<uint32_t>, SDL_SCANCODE_COUNT> KeyDownPulses;
        std::array<std::atomic<uint32_t>, SDL_SCANCODE_COUNT> KeyUpPulses;
        std::array<std::atomic<uint32_t>, 6> MouseDownPulses;
        std::array<std::atomic<uint32_t>, 6> MouseUpPulses;

        std::atomic<float> MouseX;
        std::atomic<float> MouseY;
        std::atomic<float> MouseXOdometer;
        std::atomic<float> MouseYOdometer;
        std::atomic<float> MouseWheelXOdometer;
        std::atomic<float> MouseWheelYOdometer;

        State();
    };

    struct LocalState {
        // These store how many events happened *this frame*
        std::array<uint32_t, SDL_SCANCODE_COUNT> KeyDownDeltas;
        std::array<uint32_t, SDL_SCANCODE_COUNT> KeyUpDeltas;
        std::array<uint32_t, 6> MouseDownDeltas;
        std::array<uint32_t, 6> MouseUpDeltas;

        float MouseX;
        float MouseY;
        float MouseXDelta;
        float MouseYDelta;
        float MouseWheelXDelta;
        float MouseWheelYDelta;


        // Cumulative totals to calculate the next delta
        std::array<uint32_t, SDL_SCANCODE_COUNT> PrevKeyDowns;
        std::array<uint32_t, SDL_SCANCODE_COUNT> PrevKeyUps;
        std::array<uint32_t, 6> PrevMouseDowns;
        std::array<uint32_t, 6> PrevMouseUps;

        float PrevMouseXOd;
        float PrevMouseYOd;
        float PrevMouseWheelXOd;
        float PrevMouseWheelYOd;


        LocalState();
    };

    void RecordEvents(State& Shared, const SDL_Event& Event);
    void UpdateLocalState(LocalState& Local, State& Shared); 
    void UpdateLocalMouseState(LocalState& Local, State& Shared);


    bool IsKeyDown(const LocalState& Local, SDL_Scancode Code);
    bool WasKeyPressed(const LocalState& Local, SDL_Scancode Code);
    bool WasKeyReleased(const LocalState& Local, SDL_Scancode Code);
    
    bool IsMouseDown(const LocalState& Local, uint8_t Button);
    bool WasMouseButtonPressed(const LocalState& Local, uint8_t Button);
    bool WasMouseButtonReleased(const LocalState& Local, uint8_t Button);

    Vec2 GetMousePos(const LocalState& Local);
    Vec2 GetMouseDelta(const LocalState& Local);
    Vec2 GetMouseWheelDelta(const LocalState& Local);

} // namespace Input

} // namespace SF
