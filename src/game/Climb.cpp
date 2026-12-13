#include "Climb.hpp"

#include <algorithm>
#include <cmath>

Box Shaft::towerBounds(float y, float height) const {
    const auto above = std::upper_bound(
        tower.begin(), tower.end(), y,
        [](float level, const Ring &r) { return level < r.lo.y; });
    const auto &below = *(above - 1);
    const float t = (y - below.lo.y) / (above->lo.y - below.lo.y);
    Box bounds{glm::mix(below.lo, above->lo, t),
               glm::mix(below.hi, above->hi, t)};
    for (auto it = above; it != tower.end() && it->lo.y < y + height; ++it) {
        bounds.lo = glm::min(bounds.lo, it->lo);
        bounds.hi = glm::max(bounds.hi, it->hi);
    }
    return bounds;
}

float staminaDrain(float ropeLength) {
    return .03f + .0875f * std::clamp(ropeLength / grappleRange, 0.f, 1.f);
}

void Climb::respawn(Camera &camera) {
    std::fill(fractureAge.begin(), fractureAge.end(), 0.f);
    character.support = -1;
    cracking = collapsed = false;
    character.feet = checkpoint;
    fallPeak = character.feet.y;
    fallTime = fallTilt = 0;
    character.velocity = {};
    hooks = {};
    aimRange = {};
    pulling = launched = false;
    breath = 0;
    mantle.reset();
    stamina = strikeFrom = strikeAge = 1;
    strikeWarning = false;
    character.grounded = true;
    recovery = fallFov = breathFov = launchPulse = 0;
    updateCamera(camera);
}

void Climb::updateCamera(Camera &camera) const {
    const float t = knockdownTime - recovery;
    const auto pose = [t](float impactEnd, float riseStart) {
        if (t < impactEnd)
            return std::expm1(-4.f * t / impactEnd) / std::expm1(-4.f);
        if (t <= riseStart)
            return 1.f;
        const float progress = (t - riseStart) / (knockdownTime - riseStart);
        return 1.f - std::log1p(6.f * progress) / std::log1p(6.f);
    };
    const float down = pose(.12f, 1.60f);
    const float back = pose(.15f, 1.35f);
    camera.position =
        character.feet + vec3(0, glm::mix(eyeHeight, .29f, down), 0);
    camera.pitchOffset = (81.f - camera.pitch) * glm::mix(fallTilt, 1.f, back);
    camera.roll = glm::mix(-13.f * back + 4.f * down, -9.f, fallTilt);
    camera.fov = Camera::baseFov + fallFov + breathFov - 6.f * down;

    if (character.grounded && character.support >= 0 &&
        !broken(character.support)) {
        const float age = fractureAge[character.support];
        const float strength = .24f + .42f * std::exp(-9.f * age) +
                               .76f * glm::smoothstep(0.f, fractureTime, age);
        camera.pitchOffset += strength * (.34f * std::sin(53.f * age) +
                                          .18f * std::sin(89.f * age));
        camera.roll += strength * (.48f * std::sin(37.f * age) +
                                   .22f * std::sin(71.f * age));
    }
}

void Climb::reset(Camera &camera, const Shaft &shaft) {
    *this = {};
    fractureAge.resize(shaft.world.groups.size());
    checkpoint = shaft.start;
    camera.yaw = -90;
    camera.pitch = 28;
    respawn(camera);
}

std::optional<SurfaceHit> Climb::ray(const Shaft &shaft, vec3 origin,
                                     vec3 direction, float range,
                                     bool concreteOnly) const {
    return shaft.world.raycast()
        .from(origin)
        .direction(direction)
        .distance(range)
        .solidsOnly(concreteOnly)
        .cast([this](int group) { return !broken(group); });
}

std::optional<SurfaceHit> Climb::target(const Camera &camera,
                                        const Shaft &shaft, float range) const {
    if (stamina <= 0 || mantle || recovery > 0)
        return {};
    auto hit = ray(shaft, camera.position, camera.forward(), range);
    if (hit && hit->normal.y < -.95f && !shaft.tower.empty() &&
        std::max(std::abs(hit->point.x), std::abs(hit->point.z)) <=
            Shaft::radiusAt(hit->point.y) + Shaft::lipWidth + .001f)
        return {};
    return hit;
}

bool Climb::grip(int hand, bool held, bool pressed, bool longRange,
                 const Camera &camera, const Shaft &shaft) {
    if (held) {
        if (pressed && !escaped && !mantle && recovery == 0) {
            hooks[hand].reset();
            if (!attached())
                breath = 0;
            aimRange[hand] = longRange ? grappleRange : handReach;
        }
        return false;
    }
    const float range = aimRange[hand];
    aimRange[hand] = 0;
    if (!range || escaped)
        return false;
    const auto hit = target(camera, shaft, range);
    if (!hit)
        return false;
    grapple(hand, hit);
    return true;
}

void Climb::grapple(int hand, const std::optional<SurfaceHit> &hit) {
    if (!hit || stamina <= 0 || mantle || recovery > 0)
        return;
    const float speed = glm::length(character.velocity);
    if (!attached() && speed > 5.f)
        character.velocity *= 5.f / speed;
    hooks[hand] = hit;

    strikeFrom = staminaTrail();
    strikeAge = 0;
    const float before = stamina;
    stamina = std::max(0.f, stamina - strikeCost);
    strikeWarning |= before > cableFrayStamina && stamina <= cableFrayStamina;
}

ClimbEvent Climb::step(float dt, vec3 wish, bool jump, const Shaft &shaft,
                       bool jumpHeld) {
    launched = false;
    cracking = collapsed = false;
    if (escaped)
        return ClimbEvent::none;

    const float focus = -7.f * glm::smoothstep(0.f, breathTime, breath);
    const float targetFov = launchPulse > 0 ? 5.f : focus;
    const float rate = launchPulse > 0 ? 24.f : 10.f;
    breathFov = glm::mix(breathFov, targetFov, 1.f - std::exp(-rate * dt));
    launchPulse = std::max(0.f, launchPulse - dt);
    if (targetFov == 0 && std::abs(breathFov) < .001f)
        breathFov = 0;
    strikeAge = std::min(1.f, strikeAge + dt);
    for (float &age : fractureAge) {
        if (age <= 0 || age >= fractureTime)
            continue;
        const float previous = age;
        age += dt;
        collapsed |= previous < fractureTime && age >= fractureTime;
        cracking |= previous < fractureTime - 1.f && age >= fractureTime - 1.f;
    }
    fallPeak = character.grounded ? character.feet.y
                                  : std::max(fallPeak, character.feet.y);
    if (broken(character.support)) {
        character.grounded = false;
        recovery = 0;
    }
    if (recovery > 0) {
        wish = {};
        jump = false;
        recovery = std::max(0.f, recovery - dt);
        if (recovery < .0001f)
            recovery = 0;
    }
    if (!character.grounded && !attached() && !mantle &&
        character.velocity.y < 0) {
        fallTime += dt;
    } else {
        fallTime = 0;
    }
    if (recovery == 0) {
        fallTilt = std::max(glm::smoothstep(1.5f, 3.5f, fallTime),
                            fallTilt * std::exp(-9.f * dt));
        if (fallTilt < .0001f)
            fallTilt = 0;
    } else if (knockdownTime - recovery >= .15f) {
        fallTilt = 0;
    }
    const float boost =
        24.f * glm::smoothstep(7.f, 24.f, -character.velocity.y);
    fallFov = glm::mix(fallFov, boost, 1.f - std::exp(-12.f * dt));
    if (fallFov < .001f)
        fallFov = 0;
    character.support = -1;
    if (mantle && broken(mantle->fragile)) {
        mantle.reset();
        character.grounded = false;
    }
    if (mantle) {
        mantle->age += dt;
        const float t = std::min(1.f, mantle->age / .38f);
        const vec3 lifted(mantle->start.x, mantle->end.y, mantle->start.z);
        character.feet =
            t < .58f
                ? glm::mix(mantle->start, lifted, glm::smoothstep(0.f, .58f, t))
                : glm::mix(lifted, mantle->end, glm::smoothstep(.58f, 1.f, t));
        if (t >= 1.f) {
            mantle.reset();
            character.grounded = true;
        }
        return ClimbEvent::none;
    }

    ClimbEvent event = strikeWarning ? ClimbEvent::fray : ClimbEvent::none;
    strikeWarning = false;
    const vec3 chest = character.feet + vec3(0, eyeHeight, 0);
    vec3 center{}, pushOff{};
    int count = 0;
    if (attached()) {
        float longest = 0;
        for (auto &hook : hooks) {
            if (!hook)
                continue;
            const vec3 delta = hook->point - chest;
            const float reach = glm::length(delta);
            if (broken(hook->group) ||
                (reach > .18f &&
                 ray(shaft, chest, delta / reach, reach - .16f, true))) {
                hook.reset();
                event = ClimbEvent::snap;
                continue;
            }
            longest = std::max(longest, reach);
            vec3 grip = hook->point + hook->normal * .52f;
            pushOff += vec3(hook->normal.x, 0, hook->normal.z);
            const vec3 point = hook->point;
            const float corner =
                shaft.tower.empty() ? 0.f : Shaft::radiusAt(point.y);
            if (corner > 0 && std::abs(hook->normal.y) < .2f &&
                std::abs(std::max(std::abs(point.x), std::abs(point.z)) -
                         corner) < .001f) {
                const int axis = std::abs(hook->normal.x) > .5f ? 2 : 0;
                const float inset = corner - std::abs(point[axis]);
                grip[axis] += std::copysign(
                    .55f * (1.f - glm::smoothstep(.2f, .65f, inset)),
                    point[axis]);
            }
            center += grip;
            ++count;
        }
        if (count) {
            const float previous = stamina;
            stamina = std::max(0.f, stamina - staminaDrain(longest) * dt);
            if (stamina <= 0) {
                hooks = {};
                event = ClimbEvent::snap;
            } else if (previous > cableFrayStamina &&
                       stamina <= cableFrayStamina &&
                       event == ClimbEvent::none) {
                event = ClimbEvent::fray;
            }
        }
    }

    if (!attached()) {
        breath = 0;
    } else if (jump || breath > 0) {
        if (jumpHeld)
            breath += dt;
        launched = breath >= breathTime - .00001f;
        jump = !jumpHeld || launched;
    }
    if (jump && attached()) {
        if (launched)
            launchPulse = .15f;
        breath = 0;
        const vec3 heading = wish != vec3(0) ? wish : pushOff;
        character.velocity = vec3(0, character.movement.jumpSpeed, 0);
        if (glm::length(heading) > .001f)
            character.velocity +=
                glm::normalize(heading) * (launched ? 11.7f : 5.7f);
        hooks = {};
        character.grounded = pulling = false;
        fallPeak = character.feet.y;
    }
    if (pulling && !attached())
        character.velocity *= .35f;
    pulling = attached();
    if (!attached()) {
        character.walk(dt, wish, jump);
    } else {
        const vec3 delta = center / float(count) - chest;
        const float distance = glm::length(delta);
        const vec3 axis = delta / std::max(distance, .001f);
        const vec3 steer = wish - axis * glm::dot(wish, axis);
        const float speed = std::min(distance * 5.f, 9.f);
        const vec3 desired = axis * speed + steer * std::min(2.6f, speed);
        character.velocity =
            glm::mix(character.velocity, desired, 1.f - std::exp(-12.f * dt));
        fallPeak = character.feet.y;
    }

    for (const auto &cable : hooks) {
        if (!cable)
            continue;
        const float distance = glm::distance(chest, cable->point);
        if (distance < (cable->distance <= handReach ? .85f : 2.15f) &&
            std::abs(cable->normal.y) < .2f) {
            for (const Box &box : shaft.world.boxes) {
                if (broken(box.group))
                    continue;
                const vec3 point = cable->point;
                if (glm::any(glm::lessThan(point, box.lo - vec3(.04f))) ||
                    glm::any(glm::greaterThan(point, box.hi + vec3(.04f))) ||
                    box.hi.y - point.y > 1.3f ||
                    box.hi.y - character.feet.y > 3.4f ||
                    character.feet.y >= box.hi.y)
                    continue;
                const vec3 inset =
                    point - cable->normal * (character.radius + .30f);
                const vec3 end(inset.x, box.hi.y + .025f, inset.z);
                if (end.x - character.radius < box.lo.x ||
                    end.x + character.radius > box.hi.x ||
                    end.z - character.radius < box.lo.z ||
                    end.z + character.radius > box.hi.z)
                    continue;
                const vec3 raised(character.feet.x, end.y, character.feet.z);
                const vec3 across = end - raised;
                const float crossing = glm::length(across);
                if (crossing > .01f &&
                    (ray(shaft, chest, vec3(0, 1, 0), end.y - character.feet.y,
                         true) ||
                     ray(shaft, raised + vec3(0, .12f, 0), across / crossing,
                         crossing, true) ||
                     ray(shaft, raised + vec3(0, character.height, 0),
                         across / crossing, crossing, true)))
                    continue;
                breath = 0;
                mantle = Mantle{character.feet, end, 0.f, box.group};
                character.velocity = {};
                hooks = {};
                aimRange = {};
                return event;
            }
        }
    }

    character.move(
        dt, shaft.world, [this](int group) { return !broken(group); },
        [&](float impactSpeed) {
            if (fallPeak - character.feet.y >= knockdownHeight &&
                impactSpeed >= 12.5f) {
                recovery = knockdownTime;
                character.velocity = {};
                hooks = {};
                aimRange = {};
                event = ClimbEvent::hardLanding;
            }
        });

    if (!shaft.tower.empty() && character.feet.y >= 0 &&
        character.feet.y < shaft.tower.back().lo.y) {
        if (character.velocity.y > 0) {
            for (std::size_t i = 1; i < shaft.tower.size(); ++i) {
                const auto &lip = shaft.tower[i];
                if (lip.lo.y == shaft.tower[i - 1].lo.y &&
                    character.clipCeiling({lip.lo, lip.hi}, dt))
                    break;
            }
        }
        character.pushOutSides(
            shaft.towerBounds(character.feet.y, character.height - .0001f));
    }

    if (character.grounded) {
        if (!attached() && event != ClimbEvent::snap)
            stamina = std::min(1.f, stamina + .38f * dt);
        if (character.support >= 0) {
            if (fractureAge[character.support] == 0.f) {
                fractureAge[character.support] = dt;
                cracking = true;
            }
        } else if (character.feet.y > checkpoint.y + 1.0f)
            checkpoint = character.feet;
        if (glm::all(glm::greaterThanEqual(character.feet, shaft.exit.lo)) &&
            glm::all(glm::lessThanEqual(character.feet, shaft.exit.hi))) {
            escaped = true;
            breath = 0;
            recovery = fallFov = breathFov = launchPulse = 0;
            hooks = {};
        }
    }

    for (std::size_t i = 0; i < shaft.salvage.size(); ++i) {
        if (!collected[i] &&
            glm::distance(character.feet, shaft.salvage[i]) < 1.55f)
            collected[i] = true;
    }
    return event;
}
