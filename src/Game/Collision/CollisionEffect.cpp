#include "Game/Collision/CollisionEffect.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectUtility.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Math/SharedConstants.h"
#include "Game/GameState/GameState.h"
#include "Game/Math/Geometry.h"
#include "Game/Sound/SoundId.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <cmath>

using Effect::System::EffectElement;

/* Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

/* The farthest the position may move and the largest angle the direction may turn (90 degrees)
 * before PlayContinuous restarts an effect of the same id (names inferred). */
static const float s_maxDistance = MetersToUnits(200.0f);
static const float s_maxAngle = 0.5f * g_pi;

/* This file's copy of the player's effect table (USA (GUPE8P) 0x8055EE40): the collision effect of
 * each type reads its effect ids from it, and SetStageCollisionEffect and ResetStageCollisionEffect
 * change entry 14 here and, through SetPlayerGroundEffect and ResetPlayerGroundEffect, in the
 * player's table. */
static GroundEffect s_effects[16] = {
    {COMMON_EFFECT_STEP_ROCK, COMMON_EFFECT_JET_CONCRETE, -1, SE_Z0004_FOOTSTEP_A},
    {-1, -1, -1, SE_Z0005_FOOTSTEP_B},
    {-1, -1, -1, SE_Z0006_FOOTSTEP_C},
    {COMMON_EFFECT_STEP_GRASS, COMMON_EFFECT_JET_GRASS, -1, SE_Z0007_FOOTSTEP_D},
    {COMMON_EFFECT_STEP_SAND, COMMON_EFFECT_JET_SAND, -1, SE_Z0008_FOOTSTEP_E},
    {COMMON_EFFECT_STEP_SAND, COMMON_EFFECT_JET_SAND, -1, SE_Z0009_FOOTSTEP_F},
    {COMMON_EFFECT_STEP_ROCK, COMMON_EFFECT_JET_ROCK, -1, SE_Z0010_FOOTSTEP_G},
    {-1, -1, -1, SE_Z0011_FOOTSTEP_H},
    {-1, -1, -1, SE_Z0012_FOOTSTEP_I},
    {COMMON_EFFECT_STEP_BK, COMMON_EFFECT_JET_BK, -1, SE_Z0013_FOOTSTEP_J},
    {COMMON_EFFECT_STEP_WATER, COMMON_EFFECT_JET_WATER, -1, SE_Z0014_FOOTSTEP_K},
    {-1, COMMON_EFFECT_JET_WIRE, -1, SE_Z0015_FOOTSTEP_L},
    {-1, COMMON_EFFECT_JET_TRON, -1, SE_Z0016_FOOTSTEP_M},
    {-1, -1, -1, SE_Z0017_FOOTSTEP_N},
    {-1, -1, -1, SE_Z0018_FOOTSTEP_O},
    {-1, -1, -1, -1},
};

/* The defaults that ResetStageCollisionEffect restores in s_effects. This table and s_effects
 * hold the same values as PlayerEffect.cpp's s_defaultEffects and s_effects, which suggests a
 * shared definition that is not recovered. */
static const GroundEffect s_defaultEffects[16] = {
    {COMMON_EFFECT_STEP_ROCK, COMMON_EFFECT_JET_CONCRETE, -1, SE_Z0004_FOOTSTEP_A},
    {-1, -1, -1, SE_Z0005_FOOTSTEP_B},
    {-1, -1, -1, SE_Z0006_FOOTSTEP_C},
    {COMMON_EFFECT_STEP_GRASS, COMMON_EFFECT_JET_GRASS, -1, SE_Z0007_FOOTSTEP_D},
    {COMMON_EFFECT_STEP_SAND, COMMON_EFFECT_JET_SAND, -1, SE_Z0008_FOOTSTEP_E},
    {COMMON_EFFECT_STEP_SAND, COMMON_EFFECT_JET_SAND, -1, SE_Z0009_FOOTSTEP_F},
    {COMMON_EFFECT_STEP_ROCK, COMMON_EFFECT_JET_ROCK, -1, SE_Z0010_FOOTSTEP_G},
    {-1, -1, -1, SE_Z0011_FOOTSTEP_H},
    {-1, -1, -1, SE_Z0012_FOOTSTEP_I},
    {COMMON_EFFECT_STEP_BK, COMMON_EFFECT_JET_BK, -1, SE_Z0013_FOOTSTEP_J},
    {COMMON_EFFECT_STEP_WATER, COMMON_EFFECT_JET_WATER, -1, SE_Z0014_FOOTSTEP_K},
    {-1, COMMON_EFFECT_JET_WIRE, -1, SE_Z0015_FOOTSTEP_L},
    {-1, COMMON_EFFECT_JET_TRON, -1, SE_Z0016_FOOTSTEP_M},
    {-1, -1, -1, SE_Z0017_FOOTSTEP_N},
    {-1, -1, -1, SE_Z0018_FOOTSTEP_O},
    {-1, -1, -1, -1},
};

/* The effect that entry 14 takes in the stage with the number stageNumber (struct and member names
 * inferred). */
struct StageCollisionEffect {
    /* 0x00 */ s32 stageNumber;
    /* 0x04 */ GroundEffect effect;
};
CHECK_SIZEOF(StageCollisionEffect, 0x14);

static StageCollisionEffect s_stageEffects[11] = {
    {301, {COMMON_EFFECT_USER_MAT1_0301, -1, -1, SE_Z0018_FOOTSTEP_O}},
    {400, {COMMON_EFFECT_USER_MAT1_0400, COMMON_EFFECT_USER_MAT1_0400_LP, -1, SE_Z0018_FOOTSTEP_O}},
    {401, {COMMON_EFFECT_USER_MAT1_0401, COMMON_EFFECT_USER_MAT1_0401_LP, -1, SE_Z0018_FOOTSTEP_O}},
    {402, {COMMON_EFFECT_STEP_0402, COMMON_EFFECT_USER0402RAIN, -1, SE_Z0018_FOOTSTEP_O}},
    {404, {COMMON_EFFECT_STEP_WATER, COMMON_EFFECT_JET_WATER, -1, SE_Z0018_FOOTSTEP_O}},
    {503, {COMMON_EFFECT_USER_MAT1_0503, -1, -1, SE_Z0018_FOOTSTEP_O}},
    {504, {COMMON_EFFECT_USER_MAT1_0504, COMMON_EFFECT_USER_MAT1_0504_LP, -1, SE_Z0018_FOOTSTEP_O}},
    {601, {-1, -1, COMMON_EFFECT_USER_MAT1_0601, SE_Z0018_FOOTSTEP_O}},
    {602, {-1, -1, COMMON_EFFECT_USER_MAT1_0602, SE_Z0018_FOOTSTEP_O}},
    {802, {-1, -1, COMMON_EFFECT_USER_MAT1_0802, SE_Z0018_FOOTSTEP_O}},
    {-1, {-1, -1, -1, -1}},
};

/* The implementation behind CollisionEffect (class and member names inferred; layout from the
 * functions below). It keeps one effect, created from the effect table by PlayContinuous or
 * PlayOneShot and stopped by Stop or the destructor.
 *
 * Unchecked contracts: kind indexes the 16 entries of s_effects without a range check. Stop and
 * the destructor lock the effect after the expiry check and use it without a null test (the other
 * three users test it). The angle test in PlayContinuous compares the dot product of the two
 * directions with a cosine, so it assumes both have unit length. */
class CollisionEffectImpl {
  public:
    CollisionEffectImpl();
    ~CollisionEffectImpl();

    void Stop();
    void PlayContinuous(const Vector3 *position, const Vector3 *direction, int attr,
                        unsigned int kind);
    void PlayOneShot(const Vector3 *position, const Vector3 *direction, int attr,
                     unsigned int kind);
    void Update(float dt);

    /* Set while a continuous effect (PlayContinuous) is shown; CollisionEffect::IsActive returns
     * it. */
    /* 0x00 */ bool m_active;
    /* Set by PlayContinuous and cleared by each Update, which stops the effect when a frame passes
     * without a request. */
    /* 0x01 */ bool m_requested;
    /* 0x04 */ boost::weak_ptr<EffectElement> m_effect;
    /* The id of the continuous effect in m_effect. */
    /* 0x0C */ int m_effectId;
    /* The position and direction of the last request. */
    /* 0x10 */ Vector3 m_position;
    /* 0x1C */ Vector3 m_direction;

  private:
    CollisionEffectImpl(const CollisionEffectImpl &);
    CollisionEffectImpl &operator=(const CollisionEffectImpl &);
};
CHECK_SIZEOF_GC(CollisionEffectImpl, 0x28);
CHECK_SIZEOF_PS2(CollisionEffectImpl, 0x30);

CollisionEffectImpl::CollisionEffectImpl() {
    m_active = false;
    m_requested = false;
#ifndef SHADOW_MATCHING
    //! @bug A one-shot can leave m_effect live before any continuous request has set m_effectId.
    // The first continuous request then compares an unset id and, on a match, reads the unset
    // position. Use -1 in portable builds so every valid continuous id starts a new effect.
    m_effectId = -1;
#endif
}

CollisionEffectImpl::~CollisionEffectImpl() {
    if (!m_effect.expired()) {
        boost::shared_ptr<EffectElement> effect = m_effect.lock();
        effect->RequestStop();
    }
}

/* Stops the effect when no request came since the last call; otherwise sets the effect's time scale
 * to dt divided by g_gameState.frameTime.play.time (a scaled frame time), or to 0 when that field
 * is 0. */
void CollisionEffectImpl::Update(float dt) {
    if (m_active && !m_requested) {
        Stop();
        return;
    }
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        float frameTime = g_gameState.frameTime.play.time;
        if (frameTime == 0.0f) {
            effect->SetTimeScale(0.0f);
        } else {
            effect->SetTimeScale(dt / frameTime);
        }
    }
    m_requested = false;
}

/* Starts the one-shot effect for the surface kind (stepEffect of its entry; none when it is -1) at
 * position, turned to direction. attr is not used. */
void CollisionEffectImpl::PlayOneShot(const Vector3 *position, const Vector3 *direction, int attr,
                                      unsigned int kind) {
    int id = s_effects[kind].stepEffect;
    if (id != -1) {
        m_effect = LaunchEffect(EFFECT_LAUNCHER_COMMON, id, 0);
        boost::shared_ptr<EffectElement> effect = m_effect.lock();
        if (effect) {
            Vector3 rotation = g_zeroVector;
            GetAngleXY(-*direction, &rotation.x, &rotation.y);
            effect->SetBasePosition(*position);
            effect->SetBaseRotation(rotation);
            effect->Resume();
        }
    }
    m_active = false;
}

/* Shows the continuous effect for the surface kind (footmarkEffect of its entry; none when it is
 * -1) at position, turned to direction. A running effect of another id, or of the same id that has
 * moved s_maxDistance or more or turned by s_maxAngle or more, is stopped and a new one started.
 * attr is not used. */
void CollisionEffectImpl::PlayContinuous(const Vector3 *position, const Vector3 *direction,
                                         int attr, unsigned int kind) {
    int id = s_effects[kind].footmarkEffect;
    bool restart = false;
    if (id == -1) {
        return;
    }

    if (!m_effect.expired()) {
        if (m_effectId != id) {
            boost::shared_ptr<EffectElement> effect = m_effect.lock();
            if (effect) {
                effect->RequestStop();
            }
            restart = true;
        } else if (Vector3(m_position - *position).LengthSquared() >=
                       s_maxDistance * s_maxDistance ||
                   /* The free Dot, not the member: the original computes the dot product before the
                    * cosine and compares it as the left operand (USA (GUPE8P)
                    * 0x803447E0-0x80344800); with the member, the cosine comes first (measured). */
                   Dot(m_direction, *direction) <= std::cos(s_maxAngle)) {
            boost::shared_ptr<EffectElement> effect = m_effect.lock();
            if (effect) {
                effect->RequestStop();
            }
            restart = true;
        }
    } else {
        restart = true;
    }

    if (restart) {
        m_effect = LaunchEffect(EFFECT_LAUNCHER_COMMON, id, 0);
    }

    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        Vector3 rotation = g_zeroVector;
        GetAngleXY(-*direction, &rotation.x, &rotation.y);
        effect->SetBasePosition(*position);
        effect->SetBaseRotation(rotation);
        effect->Resume();
    }
    m_active = true;
    m_requested = true;
    m_effectId = id;
    m_position = *position;
    m_direction = *direction;
}

/* Stops the effect and clears both flags. */
void CollisionEffectImpl::Stop() {
    if (!m_effect.expired()) {
        boost::shared_ptr<EffectElement> effect = m_effect.lock();
        effect->RequestStop();
    }
    m_active = false;
    m_requested = false;
}

CollisionEffect::CollisionEffect() : m_impl(new CollisionEffectImpl) {}

CollisionEffect::~CollisionEffect() {}

void CollisionEffect::Update(float dt) {
    m_impl->Update(dt);
}

void CollisionEffect::PlayOneShot(const Vector3 *position, const Vector3 *direction, int attr,
                                  unsigned int kind) {
    m_impl->PlayOneShot(position, direction, attr, kind);
}

void CollisionEffect::PlayContinuous(const Vector3 *position, const Vector3 *direction, int attr,
                                     unsigned int kind) {
    m_impl->PlayContinuous(position, direction, attr, kind);
}

void CollisionEffect::Stop() {
    m_impl->Stop();
}

bool CollisionEffect::IsActive() {
    return m_impl->m_active;
}

/* Sets entry 14 of both effect tables to the entry of the current stage in s_stageEffects (name
 * inferred; the empty signature is inferred, as for ResetStageCollisionEffect: neither reads an
 * argument register). The original searches 59 entries, as many as there are stages (Stage::Count),
 * while the table has 11, the last with the number -1, so for a stage that is not in the table it
 * reads past the end (USA (GUPE8P) 0x80344438). Portable builds search the table's own entries. */
void SetStageCollisionEffect() {
#ifdef SHADOW_MATCHING
    const int count = Stage::Count;
#else
    const int count = sizeof(s_stageEffects) / sizeof(s_stageEffects[0]);
#endif
    int stageNumber = g_gameState.currentStage.stageNumber;
    for (int i = 0; i < count; i++) {
        if (stageNumber == s_stageEffects[i].stageNumber) {
            s_effects[14] = s_stageEffects[i].effect;
            SetPlayerGroundEffect(14, s_effects[14].stepEffect, s_effects[14].footmarkEffect,
                                  s_effects[14].contactEffect, s_effects[14].stepSound);
            break;
        }
    }
}

/* Restores entry 14 of both effect tables to its default (name inferred). */
void ResetStageCollisionEffect() {
    s_effects[14] = s_defaultEffects[14];
    ResetPlayerGroundEffect(14);
}
