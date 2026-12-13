#pragma once

#include "Climb.hpp"
#include "engine/audio/Audio.hpp"
#include <filesystem>
#include <random>

class ReelAudio {
  public:
    ReelAudio(AudioSystem &audio, const std::filesystem::path &root);
    ReelAudio(const ReelAudio &) = delete;
    ReelAudio &operator=(const ReelAudio &) = delete;

    void scheduleImpact(int hand, const std::optional<SurfaceHit> &hit,
                        double now);
    void crumble();
    void footsteps(float distance);
    void event(ClimbEvent event);
    void update(const Camera &camera, double now);
    void setVolume(int percent);
    void silence();

  private:
    enum Cue {
        grapple1,
        grapple2,
        grapple3,
        collapse,
        step1,
        step2,
        step3,
        step4,
        step5,
        step6,
        step7,
        step8,
        cueCount
    };
    struct Impact {
        vec3 point;
        double time;
    };

    AudioSystem &audio;
    AudioReverb shaftReverb;
    std::array<AudioBuffer, cueCount> sounds{};
    std::array<std::optional<Impact>, 2> pendingImpacts{};
    std::mt19937 random{std::random_device{}()};
    float untilStep = .22f;
    int nextStep = step1;
    Cue lastHit = cueCount;
    void playImpact(vec3 point);
};
