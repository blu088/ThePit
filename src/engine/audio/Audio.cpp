#include "Audio.hpp"

#include "engine/core/Debug.hpp"
#include <AL/al.h>
#include <AL/alc.h>
#include <AL/efx.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <numeric>
#include <sndfile.h>
#include <vector>

struct AudioSystem::Backend {
    ALCdevice *device = nullptr;
    ALCcontext *context = nullptr, *previous = nullptr;
    std::vector<ALuint> buffers, sources, slots;
    LPALDELETEAUXILIARYEFFECTSLOTS deleteSlots = nullptr;

    ALuint acquire() {
        for (auto source : sources) {
            ALint state;
            alGetSourcei(source, AL_SOURCE_STATE, &state);
            if (state != AL_PLAYING)
                return source;
        }
        if (sources.size() >= 32)
            return 0;
        ALuint source = 0;
        alGenSources(1, &source);
        if (alGetError() != AL_NO_ERROR)
            return 0;
        sources.push_back(source);
        return source;
    }
};

AudioSystem::AudioSystem() : backend(std::make_unique<Backend>()) {
    auto &b = *backend;
    b.device = alcOpenDevice(nullptr);
    if (!b.device)
        return;
    b.previous = alcGetCurrentContext();
    b.context = alcCreateContext(b.device, nullptr);
    if (b.context && !alcMakeContextCurrent(b.context)) {
        alcDestroyContext(b.context);
        b.context = nullptr;
    }
}

bool AudioSystem::available() const {
    return backend->context && alcGetCurrentContext() == backend->context;
}

AudioSystem::~AudioSystem() {
    auto &b = *backend;
    if (b.context) {
        auto *previous = alcGetCurrentContext();
        if (alcMakeContextCurrent(b.context)) {
            for (auto source : b.sources)
                alDeleteSources(1, &source);
            for (auto buffer : b.buffers)
                alDeleteBuffers(1, &buffer);
            for (auto slot : b.slots)
                b.deleteSlots(1, &slot);
            alcMakeContextCurrent(previous == b.context ? b.previous
                                                        : previous);
        }
        alcDestroyContext(b.context);
    }
    if (b.device)
        alcCloseDevice(b.device);
}

AudioClip &AudioClip::trim(double offset, double duration) {
    start = offset;
    length = duration;
    return *this;
}

AudioClip &AudioClip::normalize(float target) {
    peak = std::clamp(target, 0.f, 1.f);
    return *this;
}

AudioClip &AudioClip::tail(double offset) {
    tailStart = offset;
    return *this;
}

AudioClip &AudioClip::stereo() {
    keepStereo = true;
    return *this;
}

AudioBuffer AudioClip::build() const { return audio.upload(*this); }

AudioBuffer AudioSystem::upload(const AudioClip &clip) {
    if (!available() || clip.start < 0 || clip.length < 0)
        return {};
    const auto &path = clip.path;
    SF_INFO info{};
    const std::unique_ptr<SNDFILE, decltype(&sf_close)> file(
        sf_open(path.c_str(), SFM_READ, &info), sf_close);
    if (!file || info.channels <= 0 || info.samplerate <= 0) {
        debug("audio cannot read " + path.filename().string());
        return {};
    }

    const auto first = sf_count_t(clip.start * info.samplerate);
    const auto available =
        clip.length > 0 ? std::min(info.frames - first,
                                   sf_count_t(clip.length * info.samplerate))
                        : info.frames - first;
    if (available <= 0 || sf_seek(file.get(), first, SEEK_SET) != first) {
        debug("audio missing clip in " + path.filename().string());
        return {};
    }
    std::vector<float> samples(std::size_t(available) * info.channels);
    const auto frames = sf_readf_float(file.get(), samples.data(), available);
    if (frames <= 0)
        return {};

    const bool stereo = clip.keepStereo && info.channels == 2;
    const int channels = stereo ? 2 : 1;
    if (info.channels != channels) {
        for (sf_count_t i = 0; i < frames; ++i) {
            const auto firstChannel = samples.begin() + i * info.channels;
            samples[i] = std::accumulate(firstChannel,
                                         firstChannel + info.channels, 0.f) /
                         float(info.channels);
        }
    }
    samples.resize(frames * channels);
    if (clip.tailStart > 0 && info.channels == 1) {
        const auto tail = sf_count_t(clip.tailStart * info.samplerate);
        if (sf_seek(file.get(), tail, SEEK_SET) == tail) {
            std::vector<float> decay(info.samplerate);
            decay.resize(
                sf_readf_float(file.get(), decay.data(), decay.size()));
            const auto blend = std::min({samples.size(), decay.size(),
                                         std::size_t(info.samplerate / 50)});
            for (std::size_t i = 0; i < blend; ++i) {
                float &sample = samples[samples.size() - blend + i];
                sample += (decay[i] - sample) * float(i + 1) / float(blend);
            }
            samples.insert(samples.end(), decay.begin() + blend, decay.end());
        }
    }
    const float dc = std::accumulate(samples.begin(), samples.end(), 0.f) /
                     float(samples.size());
    float peak = 0;
    for (float &sample : samples) {
        sample -= dc;
        peak = std::max(peak, std::abs(sample));
    }
    if (peak < 1e-7f)
        return {};

    const float scale = clip.peak < 0 ? 1.f : clip.peak / peak;
    std::vector<std::int16_t> pcm(samples.size());
    for (std::size_t i = 0; i < pcm.size(); ++i) {
        const float fade = std::min(
            {1.f, float(i / channels) * 650.f / info.samplerate,
             float((pcm.size() - 1 - i) / channels) * 55.f / info.samplerate});
        pcm[i] = std::int16_t(std::clamp(samples[i] * scale * fade, -1.f, 1.f) *
                              32767.f);
    }
    AudioBuffer buffer;
    alGenBuffers(1, &buffer.id);
    if (alGetError() != AL_NO_ERROR)
        return {};
    alBufferData(buffer.id, stereo ? AL_FORMAT_STEREO16 : AL_FORMAT_MONO16,
                 pcm.data(), ALsizei(pcm.size() * sizeof(std::int16_t)),
                 info.samplerate);
    if (alGetError() != AL_NO_ERROR) {
        alDeleteBuffers(1, &buffer.id);
        return {};
    }
    buffer.owner = this;
    backend->buffers.push_back(buffer.id);
    return buffer;
}

AudioReverb AudioSystem::reverb(const ReverbSettings &settings) {
    if (!available() || !alcIsExtensionPresent(backend->device, "ALC_EXT_EFX"))
        return {};
    const auto genEffect =
        reinterpret_cast<LPALGENEFFECTS>(alGetProcAddress("alGenEffects"));
    const auto effectType =
        reinterpret_cast<LPALEFFECTI>(alGetProcAddress("alEffecti"));
    const auto effectf =
        reinterpret_cast<LPALEFFECTF>(alGetProcAddress("alEffectf"));
    const auto genSlot = reinterpret_cast<LPALGENAUXILIARYEFFECTSLOTS>(
        alGetProcAddress("alGenAuxiliaryEffectSlots"));
    const auto slotEffect = reinterpret_cast<LPALAUXILIARYEFFECTSLOTI>(
        alGetProcAddress("alAuxiliaryEffectSloti"));
    const auto deleteEffect = reinterpret_cast<LPALDELETEEFFECTS>(
        alGetProcAddress("alDeleteEffects"));
    backend->deleteSlots = reinterpret_cast<LPALDELETEAUXILIARYEFFECTSLOTS>(
        alGetProcAddress("alDeleteAuxiliaryEffectSlots"));
    if (!genEffect || !effectType || !effectf || !genSlot || !slotEffect ||
        !deleteEffect || !backend->deleteSlots)
        return {};

    ALuint echo = 0;
    genEffect(1, &echo);
    if (alGetError() != AL_NO_ERROR)
        return {};
    effectType(echo, AL_EFFECT_TYPE, AL_EFFECT_EAXREVERB);
    effectf(echo, AL_EAXREVERB_DIFFUSION, settings.diffusion);
    effectf(echo, AL_EAXREVERB_GAIN, settings.gain);
    effectf(echo, AL_EAXREVERB_GAINHF, settings.gainHF);
    effectf(echo, AL_EAXREVERB_DECAY_TIME, settings.decay);
    effectf(echo, AL_EAXREVERB_DECAY_HFRATIO, settings.decayHF);
    effectf(echo, AL_EAXREVERB_REFLECTIONS_GAIN, settings.reflections);
    effectf(echo, AL_EAXREVERB_REFLECTIONS_DELAY, settings.reflectionDelay);
    effectf(echo, AL_EAXREVERB_LATE_REVERB_GAIN, settings.lateGain);
    effectf(echo, AL_EAXREVERB_LATE_REVERB_DELAY, settings.lateDelay);
    effectf(echo, AL_EAXREVERB_ECHO_TIME, settings.echoTime);
    effectf(echo, AL_EAXREVERB_ECHO_DEPTH, settings.echoDepth);
    AudioReverb effect;
    if (alGetError() == AL_NO_ERROR) {
        genSlot(1, &effect.slot);
        if (effect.slot)
            slotEffect(effect.slot, AL_EFFECTSLOT_EFFECT, ALint(echo));
    }
    deleteEffect(1, &echo);
    if (alGetError() != AL_NO_ERROR || !effect.slot) {
        if (effect.slot)
            backend->deleteSlots(1, &effect.slot);
        return {};
    }
    effect.owner = this;
    backend->slots.push_back(effect.slot);
    return effect;
}

AudioSource &AudioSource::position(glm::vec3 value) {
    point = value;
    spatial = true;
    return *this;
}

AudioSource &AudioSource::attenuation(float referenceDistance, float factor) {
    distance = referenceDistance;
    rolloff = factor;
    return *this;
}

AudioSource &AudioSource::volume(float value) {
    gain = value;
    return *this;
}

AudioSource &AudioSource::pitch(float value) {
    rate = value;
    return *this;
}

AudioSource &AudioSource::reverb(AudioReverb value) {
    effect = value;
    return *this;
}

bool AudioSource::submit() const { return audio.submit(*this); }

bool AudioSystem::submit(const AudioSource &s) {
    if (!available() || s.buffer.owner != this ||
        (s.effect && s.effect.owner != this) || s.rate <= 0 || s.gain < 0 ||
        s.distance <= 0 || s.rolloff < 0)
        return false;
    const ALuint source = backend->acquire();
    if (!source)
        return false;
    alSourcei(source, AL_BUFFER, ALint(s.buffer.id));
    alSourcei(source, AL_SOURCE_RELATIVE, s.spatial ? AL_FALSE : AL_TRUE);
    alSource3f(source, AL_POSITION, s.point.x, s.point.y, s.point.z);
    alSourcef(source, AL_REFERENCE_DISTANCE, s.distance);
    alSourcef(source, AL_ROLLOFF_FACTOR, s.rolloff);
    alSourcef(source, AL_GAIN, s.gain);
    alSourcef(source, AL_PITCH, s.rate);
    if (!backend->slots.empty())
        alSource3i(source, AL_AUXILIARY_SEND_FILTER, ALint(s.effect.slot), 0,
                   AL_FILTER_NULL);
    if (alGetError() != AL_NO_ERROR)
        return false;
    alSourcePlay(source);
    return alGetError() == AL_NO_ERROR;
}

void AudioSystem::listener(const AudioListener &l) {
    if (!available())
        return;
    const ALfloat orientation[]{l.forward.x, l.forward.y, l.forward.z,
                                l.up.x,      l.up.y,      l.up.z};
    alListener3f(AL_POSITION, l.position.x, l.position.y, l.position.z);
    alListenerfv(AL_ORIENTATION, orientation);
}

void AudioSystem::volume(float gain) {
    if (available())
        alListenerf(AL_GAIN, std::max(0.f, gain));
}

void AudioSystem::stop(AudioBuffer sound) {
    if (!available() || sound.owner != this)
        return;
    for (auto source : backend->sources) {
        ALint buffer;
        alGetSourcei(source, AL_BUFFER, &buffer);
        if (ALuint(buffer) == sound.id)
            alSourceStop(source);
    }
}

void AudioSystem::stopAll() {
    if (available())
        for (auto source : backend->sources)
            alSourceStop(source);
}
