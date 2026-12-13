#pragma once
#include <algorithm>
#include <chrono>
#include <stdexcept>

class Clock {
  public:
    explicit Clock(double hz = 120) : step(1.0 / hz) {
        if (hz <= 0)
            throw std::invalid_argument("expected a positive tick rate");
    }
    void tick() {
        const auto next = Timer::now();
        advance(std::chrono::duration<double>(next - previous).count());
        previous = next;
    }
    void advance(double seconds) {
        elapsed += seconds;
        accumulator += std::clamp(seconds, 0., .05);
    }
    double now() const { return elapsed; }
    float fixedDelta() const { return float(step); }
    bool fixedStep() {
        if (accumulator < step)
            return false;
        accumulator -= step;
        return true;
    }
    void discardSteps() { accumulator = 0; }

  private:
    using Timer = std::chrono::steady_clock;
    Timer::time_point previous = Timer::now();
    double step, elapsed = 0, accumulator = 0;
};
