#pragma once
#include <algorithm>

// A driver can accept vsync but return every picture immediately. Detect that
// before rate measurement can mistake the application's own clock for vsync.
// Then the pictures keep to a fixed 60 a second: each one due a 60th after the one
// before (Until), not a 60th after the work ended. Waiting "a 60th less the work"
// drifted with every sleep's overshoot, so the game's frames came two at a time and
// its sound ran short between them: slow, crackling GBA sound with fast forward off
// (#271). A picture already late is not waited for again, and one late by more than
// two 60ths starts the schedule again from then.
struct PresentClock
{
    int quick = 0;
    bool unpaced = false;
    double next = -1; // (when the next picture is due, in seconds on the caller's clock)

    bool Observe(double blocked)
    {
        if (!unpaced)
        {
            quick = blocked < 0.0005 ? quick + 1 : 0;
            unpaced = quick >= 12;
        }
        return unpaced;
    }

    // Seconds to wait from now (seconds on a steady clock) for the next picture.
    double Until(double now)
    {
        if (!unpaced) return 0.0;
        const double step = 1.0 / 60.0;
        if (next < 0 || now - next > 2 * step || next - now > 2 * step) next = now;
        next += step;
        return std::max(0.0, next - now);
    }
};
