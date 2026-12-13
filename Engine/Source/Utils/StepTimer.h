#pragma once

#include <algorithm>
#include <chrono>

class StepTimer
{
public:
    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;

    explicit StepTimer(double maxDeltaSeconds = 0.1)
        : maxDeltaSeconds_(maxDeltaSeconds)
    {
        Reset();
    }

    void Reset()
    {
        startTime_ = Clock::now();
        lastTime_ = startTime_;
        deltaSeconds_ = 0.0;
        totalSeconds_ = 0.0;
        frameCount_ = 0;
    }

    void SetMaxDeltaSeconds(double maxDelta)
    {
        maxDeltaSeconds_ = std::max(0.0, maxDelta);
    }

    // Avanza el timer un frame y devuelve el delta en segundos (double).
    double Tick()
    {
        const TimePoint now = Clock::now();
        const std::chrono::duration<double> elapsed = now - lastTime_;
        lastTime_ = now;

        double dt = elapsed.count();
        if (dt < 0.0)
        {
            dt = 0.0;
        }
        else if (maxDeltaSeconds_ > 0.0 && dt > maxDeltaSeconds_)
        {
            dt = maxDeltaSeconds_;
        }

        deltaSeconds_ = dt;
        totalSeconds_ += dt;
        ++frameCount_;
        return deltaSeconds_;
    }

    double GetDeltaSeconds() const { return deltaSeconds_; }
    double GetTotalSeconds() const { return totalSeconds_; }
    uint64_t GetFrameCount() const { return frameCount_; }

private:
    TimePoint startTime_{};
    TimePoint lastTime_{};
    double deltaSeconds_ = 0.0;
    double totalSeconds_ = 0.0;
    double maxDeltaSeconds_ = 0.1;
    uint64_t frameCount_ = 0;
};