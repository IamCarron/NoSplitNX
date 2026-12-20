#pragma once

// Decide from the rate the game actually runs at, including the time spent drawing it.
// An isolated late frame should not change the mode. Try again once normal speed has
// held for a while, with more time between retries in a scene that remains expensive.
class SwitchInterpolation
{
public:
    bool Update(double nowMs, bool requested, bool playing)
    {
        if (!requested)
        {
            *this = {};
            return false;
        }
        if (!playing)
        {
            ResetWindow();
            return false;
        }
        if (!frames)
            windowStart = nowMs;
        else if (nowMs - lastFrame > 18.2)
            lateFrames++;
        lastFrame = nowMs;
        if (frames++ != WindowFrames) return enabled;

        const double frameMs = (nowMs - windowStart) / WindowFrames;
        const bool overloaded = frameMs > 18.2 && lateFrames >= 10;
        windowStart = nowMs;
        frames = 1;
        lateFrames = 0;
        if (enabled && overloaded)
        {
            enabled = false;
            healthyWindows = 0;
        }
        else if (!enabled)
        {
            healthyWindows = frameMs <= 16.9 ? healthyWindows + 1 : 0;
            if (healthyWindows >= retryWindows)
            {
                enabled = true;
                healthyWindows = 0;
                if (retryWindows < 16) retryWindows *= 2;
            }
        }
        else if (frameMs > 16.9)
            healthyWindows = 0;
        else if (++healthyWindows >= 24)
        {
            healthyWindows = 24;
            retryWindows = 4;
        }
        return enabled;
    }

private:
    void ResetWindow()
    {
        frames = 0;
        lateFrames = 0;
        healthyWindows = 0;
    }

    static constexpr int WindowFrames = 30;
    double windowStart = 0, lastFrame = 0;
    int frames = 0, lateFrames = 0, healthyWindows = 0, retryWindows = 4;
    bool enabled = true;
};
