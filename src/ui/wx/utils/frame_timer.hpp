#pragma once

#include <chrono>

namespace Silver::utils {

    // Fixed-timestep accumulator with catch-up and FPS tracking.
    // Call tryAdvance() on each idle tick; it returns how many emulator frames
    // the caller should simulate (0 when it's not time yet, 1..maxCatchup otherwise).
    // Header-only so it doesn't trigger a CMake reconfigure when edited.
    class FrameTimer {
    public:
        using Clock    = std::chrono::steady_clock;
        using Duration = std::chrono::microseconds;

        explicit FrameTimer(Duration target = Duration(16666), int maxCatchup = 5) :
            target_(target),
            maxCatchup_(maxCatchup),
            lastFrameTime_(Clock::now()),
            lastTickTime_(Clock::now()) { }

        // Returns frame count to simulate this tick. Advances internal clock.
        int tryAdvance() {
            auto now     = Clock::now();
            auto elapsed = std::chrono::duration_cast<Duration>(now - lastFrameTime_);
            if(elapsed < target_) {
                return 0;
            }

            int frames = 0;
            while(elapsed >= target_ && frames < maxCatchup_) {
                lastFrameTime_ += target_;
                elapsed -= target_;
                frames++;
            }

            // If we're still behind after the catch-up cap, snap forward so we don't
            // spiral trying to make up the backlog forever.
            if(elapsed >= target_) {
                lastFrameTime_ = now;
            }

            // Exponentially-weighted FPS: measure wall-clock time between non-zero
            // advances and scale by frames simulated.
            auto wallDelta = std::chrono::duration_cast<Duration>(now - lastTickTime_);
            if(wallDelta.count() > 0) {
                float instant = static_cast<float>(frames) * 1'000'000.0f
                              / static_cast<float>(wallDelta.count());
                constexpr float alpha = 0.1f;
                fps_ = (fps_ == 0.0f) ? instant : (alpha * instant + (1.0f - alpha) * fps_);
            }
            lastTickTime_ = now;

            return frames;
        }

        // Snap internal clock to "now" and clear FPS state — e.g. after a long pause.
        void reset() {
            auto now       = Clock::now();
            lastFrameTime_ = now;
            lastTickTime_  = now;
            fps_           = 0.0f;
        }

        // Exponentially-averaged frames-per-second over recent ticks.
        [[nodiscard]] float fps() const { return fps_; }

    private:
        Duration          target_;
        int               maxCatchup_;
        Clock::time_point lastFrameTime_;
        Clock::time_point lastTickTime_;
        float             fps_ = 0.0f;
    };

} // namespace Silver::utils
