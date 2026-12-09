#include "../frontend/switch_interpolation.h"
#include <cassert>

int main()
{
    SwitchInterpolation mode;
    double now = 0;
    auto frames = [&](int n, double ms, bool requested = true, bool playing = true) {
        bool result = false;
        for (int i = 0; i < n; ++i) { now += ms; result = mode.Update(now, requested, playing); }
        return result;
    };
    assert(frames(100, 16.7));
    assert(frames(1, 50)); // A single late frame must not switch modes.
    assert(frames(60, 16.7));
    assert(!frames(65, 24));
    assert(!frames(1, 16.7, true, false)); // Pause or fast forward resets the sampling window.
    assert(!frames(90, 16.7));
    assert(frames(40, 16.7));
    assert(!frames(65, 24));
    assert(!frames(150, 16.7)); // Repeated overload increases the retry interval.
    assert(frames(150, 16.7));
    assert(!frames(1, 16.7, false)); // Disabling the option clears the adaptive history.
    assert(frames(1, 16.7));
}
