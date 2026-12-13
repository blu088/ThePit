#pragma once

#include <filesystem>
#include <glm/vec3.hpp>
#include <memory>

class AudioSystem;

struct AudioBuffer {
    explicit operator bool() const { return id != 0; }

  private:
    friend class AudioSystem;
    const AudioSystem *owner = nullptr;
    unsigned id = 0;
};

struct AudioReverb {
    explicit operator bool() const { return slot != 0; }

  private:
    friend class AudioSystem;
    const AudioSystem *owner = nullptr;
    unsigned slot = 0;
};

struct ReverbSettings {
    float diffusion = 1, gain = .32f, gainHF = .89f;
    float decay = 1.49f, decayHF = .83f;
    float reflections = .05f, reflectionDelay = .007f;
    float lateGain = 1.26f, lateDelay = .011f;
    float echoTime = .25f, echoDepth = 0;
};

struct AudioListener {
    glm::vec3 position{}, forward{0, 0, -1}, up{0, 1, 0};
};

class AudioClip {
  public:
    AudioClip &trim(double startSeconds, double durationSeconds);
    AudioClip &normalize(float peak);
    AudioClip &tail(double startSeconds);
    AudioClip &stereo();
    AudioBuffer build() const;

  private:
    friend class AudioSystem;
    AudioClip(AudioSystem &system, const std::filesystem::path &file)
        : audio(system), path(file) {}
    AudioSystem &audio;
    std::filesystem::path path;
    double start = 0, length = 0, tailStart = 0;
    float peak = -1;
    bool keepStereo = false;
};

class AudioSource {
  public:
    AudioSource &position(glm::vec3 point);
    AudioSource &attenuation(float referenceDistance, float rolloff);
    AudioSource &volume(float gain);
    AudioSource &pitch(float multiplier);
    AudioSource &reverb(AudioReverb effect);
    bool submit() const;

  private:
    friend class AudioSystem;
    AudioSource(AudioSystem &system, AudioBuffer sound)
        : audio(system), buffer(sound) {}
    AudioSystem &audio;
    AudioBuffer buffer;
    AudioReverb effect;
    glm::vec3 point{};
    bool spatial = false;
    float distance = 1, rolloff = 1, gain = 1, rate = 1;
};

class AudioSystem {
  public:
    AudioSystem();
    ~AudioSystem();
    bool available() const;
    AudioClip load(const std::filesystem::path &file) { return {*this, file}; }
    AudioSource play(AudioBuffer sound) { return {*this, sound}; }
    AudioReverb reverb(const ReverbSettings &settings);
    void listener(const AudioListener &listener);
    void volume(float gain);
    void stop(AudioBuffer sound);
    void stopAll();

  private:
    friend class AudioClip;
    friend class AudioSource;
    AudioBuffer upload(const AudioClip &clip);
    bool submit(const AudioSource &source);
    struct Backend;
    std::unique_ptr<Backend> backend;
};
