#include "Game/CollisionEffect.h"
#include "Game/EffectElement.h"
#include "Game/PlayerEffect.h"
#include "Game/SharedConstants.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <cmath>

using Effect::System::EffectElement;

/* Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

/* This file's copy of the player's effect table (USA (GUPE8P) 0x8055EE40): the collision effect
 * of each type reads its effect ids from it, and fn_80344420 and fn_803443CC change entry 14 here
 * and, through fn_800A2730 and fn_800A26F0, in the player's table. */
static UnkEffectEntry_805217E0 s_effects[16] = {
    {0x20, 0x56, -1, 0x7004}, {-1, -1, -1, 0x7005},     {-1, -1, -1, 0x7006},
    {0x22, 0x35, -1, 0x7007}, {0x21, 0x2E, -1, 0x7008}, {0x21, 0x2E, -1, 0x7009},
    {0x20, 0x32, -1, 0x700A}, {-1, -1, -1, 0x700B},     {-1, -1, -1, 0x700C},
    {0x67, 0x64, -1, 0x700D}, {0x2B, 0x2F, -1, 0x700E}, {-1, 0x59, -1, 0x700F},
    {-1, 0x1A6, -1, 0x7010},  {-1, -1, -1, 0x7011},     {-1, -1, -1, 0x7012},
    {-1, -1, -1, -1},
};

/* The defaults that fn_803443CC restores in s_effects. This table and s_effects hold the same
 * values as PlayerEffect.cpp's s_defaultEffects and s_effects, which suggests a shared definition
 * that is not recovered. */
static const UnkEffectEntry_805217E0 s_defaultEffects[16] = {
    {0x20, 0x56, -1, 0x7004}, {-1, -1, -1, 0x7005},     {-1, -1, -1, 0x7006},
    {0x22, 0x35, -1, 0x7007}, {0x21, 0x2E, -1, 0x7008}, {0x21, 0x2E, -1, 0x7009},
    {0x20, 0x32, -1, 0x700A}, {-1, -1, -1, 0x700B},     {-1, -1, -1, 0x700C},
    {0x67, 0x64, -1, 0x700D}, {0x2B, 0x2F, -1, 0x700E}, {-1, 0x59, -1, 0x700F},
    {-1, 0x1A6, -1, 0x7010},  {-1, -1, -1, 0x7011},     {-1, -1, -1, 0x7012},
    {-1, -1, -1, -1},
};

/* The effect entry 14 takes in a stage (placeholder name; the stage word is
 * lbl_8057D6A0.field_0xA8.field_0x0). */
struct UnkStageEffect_8055EF40 {
    /* 0x00 */ s32 stage;
    /* 0x04 */ UnkEffectEntry_805217E0 effect;
};
CHECK_SIZEOF(UnkStageEffect_8055EF40, 0x14);

static UnkStageEffect_8055EF40 s_stageEffects[11] = {
    {0x12D, {0x25D, -1, -1, 0x7012}},
    {0x190, {0x268, 0x262, -1, 0x7012}},
    {0x191, {0x247, 0x24D, -1, 0x7012}},
    {0x192, {0x68, 0x61, -1, 0x7012}},
    {0x194, {0x2B, 0x2F, -1, 0x7012}},
    {0x1F7, {0x244, -1, -1, 0x7012}},
    {0x1F8, {0x24C, 0x251, -1, 0x7012}},
    {0x259, {-1, -1, 0x241, 0x7012}},
    {0x25A, {-1, -1, 0x144, 0x7012}},
    {0x322, {-1, -1, 0x242, 0x7012}},
    {-1, {-1, -1, -1, -1}},
};

/* The farthest the position may move (2000 units) and the largest angle the direction may turn
 * (90 degrees, in radians) before fn_803446E8 restarts an effect of the same id (names inferred;
 * read-only after startup, const inferred).
 * Matching workaround: the original's static initialiser stores 2000.0f to s_maxDistance at
 * startup (USA (GUPE8P) 0x80344C80); a literal initialiser places it in .sdata instead.
 * UnkStartupFloat_800E2570 supplies that dynamic initialisation, as in PoleHolder.cpp. Revisit
 * when the original initialiser is known. */
static const float s_maxDistance = UnkStartupFloat_800E2570(2000.0f).value;
static const float s_maxAngle = 0.5f * lbl_805FAD38;

/* The state behind CollisionEffect (placeholder name after its first function; layout from the
 * functions below, member names inferred). It keeps one effect, created from the effect table by
 * fn_803446E8 or fn_80344980 and stopped by fn_80344650 or the destructor.
 *
 * Unchecked contracts: type indexes the 16 entries of s_effects without a range check.
 * fn_80344650 and the destructor lock the effect after the expiry check and use it without a null
 * test (the other three users test it). The angle test in fn_803446E8 compares the dot product
 * of the two directions with a cosine, so it assumes both have unit length. */
class UnkCollisionEffectState_80344650 {
  public:
    UnkCollisionEffectState_80344650();
    ~UnkCollisionEffectState_80344650();

    void fn_80344650();
    void fn_803446E8(const Fn8040Vector3 *position, const Fn8040Vector3 *direction, int arg2,
                     unsigned int type);
    void fn_80344980(const Fn8040Vector3 *position, const Fn8040Vector3 *direction, int arg2,
                     unsigned int type);
    void fn_80344A90(float dt);

    /* Set while a continuous effect (fn_803446E8) is shown; CollisionEffect::fn_803444B0 returns
     * it. */
    /* 0x00 */ bool m_active;
    /* Set by fn_803446E8 and cleared by each fn_80344A90, which stops the effect when a frame
     * passes without a request. */
    /* 0x01 */ bool m_requested;
    /* 0x04 */ boost::weak_ptr<EffectElement> m_effect;
    /* The id of the continuous effect in m_effect. */
    /* 0x0C */ int m_effectId;
    /* The position and direction of the last request. */
    /* 0x10 */ Fn8040Vector3 m_position;
    /* 0x1C */ Fn8040Vector3 m_direction;

  private:
    UnkCollisionEffectState_80344650(const UnkCollisionEffectState_80344650 &);
    UnkCollisionEffectState_80344650 &operator=(const UnkCollisionEffectState_80344650 &);
};
CHECK_SIZEOF(UnkCollisionEffectState_80344650, 0x28);

UnkCollisionEffectState_80344650::UnkCollisionEffectState_80344650() {
    m_active = false;
    m_requested = false;
#ifndef SHADOW_MATCHING
    //! @bug A one-shot can leave m_effect live before any continuous request has set m_effectId.
    // The first continuous request then compares an unset id and, on a match, reads the unset
    // position. Use -1 in portable builds so every valid continuous id starts a new effect.
    m_effectId = -1;
#endif
}

/* Matching workaround: auto_inline around this destructor, the form used for checked_delete
 * chains. The original keeps checked_delete<UnkCollisionEffectState_80344650> (USA (GUPE8P)
 * 0x803445E4) out of line and has it call this destructor; without the pragma checked_delete is
 * expanded into ~scoped_ptr (0x80344598) and both differ (measured). Revisit with the destructor
 * pragma decision. */
#pragma auto_inline on
UnkCollisionEffectState_80344650::~UnkCollisionEffectState_80344650() {
    if (!m_effect.expired()) {
        boost::shared_ptr<EffectElement> effect = m_effect.lock();
        effect->RequestStop();
    }
}
#pragma auto_inline reset

/* Stops the effect when no request came since the last call; otherwise sets the effect's time
 * scale to dt divided by field_0xC.field_0xC of lbl_8057D6A0 (a scaled frame time), or to 0 when
 * that field is 0. */
void UnkCollisionEffectState_80344650::fn_80344A90(float dt) {
    if (m_active && !m_requested) {
        fn_80344650();
    } else {
        boost::shared_ptr<EffectElement> effect = m_effect.lock();
        if (effect) {
            float frameTime = lbl_8057D6A0.field_0xC.field_0xC;
            if (frameTime == 0.0f) {
                effect->SetTimeScale(0.0f);
            } else {
                effect->SetTimeScale(dt / frameTime);
            }
        }
        m_requested = false;
    }
}

/* Starts the one-shot effect of the type (field_0x0 of its entry; none when it is -1) at
 * position, turned to direction. arg2 is not used. */
void UnkCollisionEffectState_80344650::fn_80344980(const Fn8040Vector3 *position,
                                                   const Fn8040Vector3 *direction, int arg2,
                                                   unsigned int type) {
    int id = s_effects[type].field_0x0;
    if (id != -1) {
        m_effect = fn_801D2BB0(0, id, 0);
        boost::shared_ptr<EffectElement> effect = m_effect.lock();
        if (effect) {
            Fn8040Vector3 rotation = lbl_805E07A0;
            fn_8003B9E8(fn_80016284(*direction), &rotation.x, &rotation.y);
            fn_80425E4C(effect.get(), *position);
            fn_80425D94(effect.get(), rotation);
            effect->ClearFlags(Effect::System::ELEMENT_FLAG_4);
        }
    }
    m_active = false;
}

/* Shows the continuous effect of the type (field_0x4 of its entry; none when it is -1) at
 * position, turned to direction. A running effect of another id, or of the same id that has moved
 * s_maxDistance or more or turned by s_maxAngle or more, is stopped and a new one started. arg2
 * is not used. */
void UnkCollisionEffectState_80344650::fn_803446E8(const Fn8040Vector3 *position,
                                                   const Fn8040Vector3 *direction, int arg2,
                                                   unsigned int type) {
    int id = s_effects[type].field_0x4;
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
        } else if (fn_8040CF2C(Fn8040Vector3(m_position - *position)) >=
                       s_maxDistance * s_maxDistance ||
                   /* The inline Dot, not a direct fn_8040CF90 call: the original computes the dot
                    * product before the cosine and compares it as the left operand (USA (GUPE8P)
                    * 0x803447E0-0x80344800); a direct call computes the cosine first (measured). */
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
        m_effect = fn_801D2BB0(0, id, 0);
    }

    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        Fn8040Vector3 rotation = lbl_805E07A0;
        fn_8003B9E8(fn_80016284(*direction), &rotation.x, &rotation.y);
        fn_80425E4C(effect.get(), *position);
        fn_80425D94(effect.get(), rotation);
        effect->ClearFlags(Effect::System::ELEMENT_FLAG_4);
    }
    m_active = true;
    m_requested = true;
    m_effectId = id;
    m_position = *position;
    m_direction = *direction;
}

/* Stops the effect and clears both flags. */
void UnkCollisionEffectState_80344650::fn_80344650() {
    if (!m_effect.expired()) {
        boost::shared_ptr<EffectElement> effect = m_effect.lock();
        effect->RequestStop();
    }
    m_active = false;
    m_requested = false;
}

CollisionEffect::CollisionEffect() : m_impl(new UnkCollisionEffectState_80344650) {}

CollisionEffect::~CollisionEffect() {}

void CollisionEffect::fn_80344528(float dt) {
    m_impl->fn_80344A90(dt);
}

void CollisionEffect::fn_80344504(const Fn8040Vector3 *position, const Fn8040Vector3 *direction,
                                  int arg2, unsigned int type) {
    m_impl->fn_80344980(position, direction, arg2, type);
}

void CollisionEffect::fn_803444E0(const Fn8040Vector3 *position, const Fn8040Vector3 *direction,
                                  int arg2, unsigned int type) {
    m_impl->fn_803446E8(position, direction, arg2, type);
}

void CollisionEffect::fn_803444BC() {
    m_impl->fn_80344650();
}

bool CollisionEffect::fn_803444B0() {
    return m_impl->m_active;
}

/* Sets entry 14 of both effect tables to the entry of the current stage in s_stageEffects
 * (placeholder name; the empty signature is inferred, as for fn_803443CC: neither reads an
 * argument register). The original searches 59 entries while the table has 11, the last with stage
 * -1, so a stage that is not in the table reads past it (USA (GUPE8P) 0x80344438). Portable builds
 * search the table's own entries. */
void fn_80344420() {
#ifdef SHADOW_MATCHING
    const int count = 59;
#else
    const int count = sizeof(s_stageEffects) / sizeof(s_stageEffects[0]);
#endif
    int stage = lbl_8057D6A0.field_0xA8.field_0x0;
    for (int i = 0; i < count; i++) {
        if (stage == s_stageEffects[i].stage) {
            s_effects[14] = s_stageEffects[i].effect;
            fn_800A2730(14, s_effects[14].field_0x0, s_effects[14].field_0x4,
                        s_effects[14].field_0x8, s_effects[14].field_0xC);
            return;
        }
    }
}

/* Restores entry 14 of both effect tables to its default (placeholder name). */
void fn_803443CC() {
    s_effects[14] = s_defaultEffects[14];
    fn_800A26F0(14);
}
