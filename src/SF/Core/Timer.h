#include <SDL3/SDL.h>

namespace SF {

struct Timer {
    uint64_t StartTicksNS = 0;
    uint64_t LastTicksNS = 0;
    uint64_t TotalElapsedNS = 0; // Integer accumulator: 584 years of NS precision

    double DeltaTime = 0.0;
    double CurrentTimeSeconds = 0.0;

    // Constants
    static constexpr double NS_TO_SEC = 1.0 / 1000000000.0;


    void Start() {
        StartTicksNS = SDL_GetTicksNS();
        LastTicksNS = StartTicksNS;
    }

    void Tick() {
        const uint64_t CurrentTicksNS = SDL_GetTicksNS();
        const uint64_t DeltaTicksNS = CurrentTicksNS - LastTicksNS;
        LastTicksNS = CurrentTicksNS;   

        TotalElapsedNS += DeltaTicksNS; 

    
        DeltaTime = static_cast<double>(DeltaTicksNS) * NS_TO_SEC;
        CurrentTimeSeconds = static_cast<double>(TotalElapsedNS) * NS_TO_SEC;
    }

    void SleepUntil(double TargetIntervalSeconds) const {
        // Technical Requirement: SDL_NS_PER_SECOND is 1,000,000,000
        const uint64_t TargetNS = static_cast<uint64_t>(TargetIntervalSeconds * (double)SDL_NS_PER_SECOND);
        const uint64_t TargetDeadlineNS = LastTicksNS + TargetNS;
        
        const uint64_t NowNS = SDL_GetTicksNS();

        if (TargetDeadlineNS > NowNS) {
            SDL_DelayPrecise(TargetDeadlineNS - NowNS);
        }
    }
    
    // Static wrapper for the SDL3 high-resolution timer
    static uint64_t GetGlobalTicksNS() {
        return SDL_GetTicksNS();
    }
};

} // namespace SF
