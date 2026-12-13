#include "ReelAudio.hpp"

ReelAudio::ReelAudio(AudioSystem &system, const std::filesystem::path &root)
    : audio(system) {
    ReverbSettings shaft;
    shaft.diffusion = .72f;
    shaft.gain = .34f;
    shaft.gainHF = .57f;
    shaft.decay = 3.3f;
    shaft.decayHF = .55f;
    shaft.reflections = .56f;
    shaft.reflectionDelay = .16f;
    shaft.lateGain = .85f;
    shaft.lateDelay = .057f;
    shaft.echoTime = .21f;
    shaft.echoDepth = .42f;
    shaftReverb = audio.reverb(shaft);

    const auto effects = root / "assets/audio";
    const auto hit = [&](const char *name) {
        return audio.load(effects / name).trim(0, .68).normalize(.78f).build();
    };
    sounds[grapple1] = hit("Grapple1.wav");
    sounds[grapple2] = hit("Grapple2.wav");
    sounds[grapple3] = hit("Grapple3.wav");
    sounds[collapse] =
        audio.load(effects / "Crumble.wav").stereo().normalize(.34f).build();

    const auto step = [&](double start, double duration, float peak) {
        return audio.load(effects / "Steps.wav")
            .trim(start, duration)
            .tail(2.14)
            .normalize(peak)
            .build();
    };
    sounds[step1] = step(0, .26, .35f);
    sounds[step2] = step(.28, .24, .27f);
    sounds[step3] = step(.53, .25, .32f);
    sounds[step4] = step(.80, .25, .30f);
    sounds[step5] = step(1.08, .25, .34f);
    sounds[step6] = step(1.35, .25, .27f);
    sounds[step7] = step(1.62, .25, .29f);
    sounds[step8] = step(1.90, .26, .31f);
}

void ReelAudio::playImpact(vec3 point) {
    std::array<Cue, 3> choices{};
    int count = 0;
    for (Cue cue : {grapple1, grapple2, grapple3})
        if (sounds[cue] && cue != lastHit)
            choices[count++] = cue;
    if (count)
        lastHit =
            choices[std::uniform_int_distribution<int>(0, count - 1)(random)];
    if (lastHit == cueCount)
        return;
    const float pitch =
        std::uniform_real_distribution<float>(.965f, 1.035f)(random);
    audio.play(sounds[lastHit])
        .position(point)
        .attenuation(6.f, .65f)
        .volume(.90f)
        .pitch(pitch)
        .reverb(shaftReverb)
        .submit();
}

void ReelAudio::scheduleImpact(int hand, const std::optional<SurfaceHit> &hit,
                               double now) {
    auto &pendingImpact = pendingImpacts[hand];
    pendingImpact.reset();
    if (hit)
        pendingImpact = Impact{hit->point, now + .040 + hit->distance / 430.0};
}

void ReelAudio::footsteps(float distance) {
    if (distance <= 0.f) {
        untilStep = .22f;
        return;
    }
    untilStep -= distance;
    if (untilStep <= 0.f) {
        audio.play(sounds[nextStep]).volume(.35f).submit();
        if (++nextStep > step8)
            nextStep = step1;
        untilStep += 1.32f;
    }
}

void ReelAudio::crumble() { audio.play(sounds[collapse]).submit(); }

void ReelAudio::event(ClimbEvent event) {
    if (event == ClimbEvent::hardLanding || event == ClimbEvent::snap)
        pendingImpacts = {};
}

void ReelAudio::setVolume(int percent) { audio.volume(percent / 100.f); }

void ReelAudio::silence() {
    untilStep = .22f;
    pendingImpacts = {};
    audio.stopAll();
}

void ReelAudio::update(const Camera &camera, double now) {
    const vec3 looking = camera.forward();
    const vec3 right = glm::normalize(glm::cross(looking, vec3(0, 1, 0)));
    audio.listener({camera.position, looking, glm::cross(right, looking)});
    for (auto &pendingImpact : pendingImpacts) {
        if (!pendingImpact || now < pendingImpact->time)
            continue;
        playImpact(pendingImpact->point);
        pendingImpact.reset();
    }
}
