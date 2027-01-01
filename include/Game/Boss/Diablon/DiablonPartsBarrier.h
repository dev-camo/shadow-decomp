#ifndef GAME_BOSS_DIABLON_DIABLONPARTSBARRIER_H
#define GAME_BOSS_DIABLON_DIABLONPARTSBARRIER_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Boss/Diablon/Diablon.h"
#include "Game/Boss/Diablon/DiablonPartsBase.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Boss {
namespace Diablon {
namespace Parts {

/* Boss::Diablon::Parts::Barrier (class name from RTTI, with PartsBase as its only base): a part
 * that CreateBarrier creates around the matrix source it is given. Each Update tracks the
 * translation of *m_matrixSrc shifted up by s_yOffset, drives the barrier state machine from
 * m_diablon->m_flags FLAG_BARRIER_REQUESTED (enabling/disabling m_colli and FLAG_BARRIER_ACTIVE,
 * and growing m_scale from 0.01f to 1.0f over 0.5 seconds), updates the collision sphere while
 * FLAG_BARRIER_ACTIVE is set, and updates the hit effect timer. Behaviour inferred; method and
 * member names are inferred unless they are placeholders, and so are the parameters' pointer,
 * reference and const spellings. */
class Barrier : public PartsBase {
  public:
    /* The values of m_state (names inferred); no other value is stored. */
    enum State {
        STATE_DISABLE = 0,
        STATE_IDLE = 1,
        STATE_DELAY = 100,
        STATE_ENABLE = 101,
        STATE_GROWING = 102,
        STATE_ACTIVE = 103
    };

    /* Builds the PartsBase under parent with the name "Barrier", stores matrix in m_matrixSrc,
     * creates the collision object via CreateCollision, sets m_hitDir to (0, 1, 0), and zeroes
     * m_effectTimer, m_state (STATE_DISABLE) and m_scale. In matching builds CreateCollision runs
     * before the constructor sets m_scale and before the first Update populates m_position, so
     * UpdateCollision passes uninitialised m_position and m_scale; the first Update disables
     * m_colli in STATE_DISABLE without calling UpdateCollision, leaving those values in place until
     * activation (STATE_ENABLE sets FLAG_BARRIER_ACTIVE and Update then calls UpdateCollision with
     * the live m_position and m_scale). Portable builds zero m_position and m_scale before
     * CreateCollision. Precondition: matrix must remain live for the lifetime of this Barrier
     * (Update dereferences m_matrixSrc unconditionally); diablon must be non-null. */
    Barrier(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon, Matrix34 *matrix);
    /* Calls DestroyCollision and, when m_effect has not expired, deactivates the effect by
     * clearing ELEMENT_ACTIVE (without clearing its matrix source pointer, so the effect must not
     * read m_matrix after this Barrier's storage is destroyed). */
    virtual ~Barrier();
    /* Updates m_position from *m_matrixSrc plus s_yOffset on Y, advances m_state:
     * - STATE_DISABLE: clears FLAG_BARRIER_ACTIVE, disables m_colli (Disable(-1)), sets m_scale to
     *   0.0f and increments m_state to STATE_IDLE.
     * - STATE_IDLE: when FLAG_BARRIER_REQUESTED is set, enters STATE_DELAY and loads m_delayTimer
     *   from m_diablon->m_params->barrierDelay.
     * - STATE_DELAY: counts m_delayTimer down by dt and increments m_state to STATE_ENABLE when
     *   m_delayTimer <= 0.0f.
     * - STATE_ENABLE: sets FLAG_BARRIER_ACTIVE, enables m_colli (Enable(-1)), sets m_scale to 0.01f
     *   and increments m_state to STATE_GROWING.
     * - STATE_GROWING: adds dt / 0.5f to m_scale; when m_scale >= 1.0f, clamps it to 1.0f and
     *   increments m_state to STATE_ACTIVE; falls through to STATE_ACTIVE.
     * - STATE_ACTIVE: when FLAG_BARRIER_REQUESTED is clear, resets m_state to STATE_DISABLE.
     * Then calls UpdateCollision when FLAG_BARRIER_ACTIVE is set, and finally UpdateEffect(dt).
     * Preconditions: m_matrixSrc, m_diablon, m_diablon->m_params (in STATE_IDLE when
     * FLAG_BARRIER_REQUESTED is set) and m_colli (in STATE_DISABLE and STATE_ENABLE) must be
     * non-null. */
    virtual void Update(float dt);

    /* The damage callback registered on m_attack (see CreateCollision): blocks the attack, sets
     * m_effectTimer to 0.25f, sets m_hitDir to the normalised vector from param.m_point to
     * m_position, calls UpdateMatrix, starts DIABLON_EFFECT_BARRIER through
     * m_diablon->m_effect->RequestEffect when m_effect has expired (the effect borrows &m_matrix as
     * its matrix source), sets Diablon::FLAG_BARRIER_HIT, and plays SE_ZE064_SHIELDING at
     * m_diablon->m_position via AudioManager::Instance()->Play(...). Preconditions: this Barrier
     * must still be alive when the callback runs, m_diablon and m_diablon->m_effect (when m_effect
     * has expired) must be non-null, the sound manager must be initialised, and the spawned effect
     * may only read m_matrix while this Barrier's storage remains valid (UpdateEffect's RequestStop
     * clears the matrix source when m_effectTimer expires; ~Barrier only deactivates the
     * effect). */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Resets m_colli when it is not null. */
    void DestroyCollision();
    /* Replaces any existing m_colli via DestroyCollision, creates a collision sphere with radius
     * s_baseRadius for m_diablon (CreateSphere with 0x202, CULLING_GROUP_BOSS and 0; passes an
     * uninitialised local Vector3 in matching builds and a zeroed Vector3 in portable builds), sets
     * its m_wantsHitInfo (m_colli is dereferenced without a null test, so CreateSphere must
     * succeed), registers an attack object via CreateAttack in m_attack, binds a raw `this` Barrier
     * pointer into OnDamage at defense level 1 when m_attack locks (so the callback may only run
     * while this Barrier is alive), and calls UpdateCollision. On the constructor path in matching
     * builds, UpdateCollision runs before m_scale is set and before the first Update populates
     * m_position; the first Update disables m_colli in STATE_DISABLE without updating its
     * transform, so the collision object gets its first valid transform on activation (STATE_ENABLE
     * sets FLAG_BARRIER_ACTIVE and Update then calls UpdateCollision). */
    void CreateCollision();
    /* When m_colli is not null, moves it to m_position and sets its size to m_scale * s_baseRadius
     * (with 0.0f, 0.0f and -2). */
    void UpdateCollision();
    /* Sets m_matrix to translation m_position, rotates it by the pitch and yaw from
     * ForwardToAngles(m_hitDir) (Y then X), and scales it uniformly by m_scale. */
    void UpdateMatrix();
    /* When m_effect has not expired, calls UpdateMatrix, counts m_effectTimer down by dt, and when
     * m_effectTimer <= 0.0f clamps it to 0.0f, requests the locked effect to stop (without a null
     * test) and resets m_effect. */
    void UpdateEffect(float dt);

    /* 0x24 */ Matrix34 *m_matrixSrc;
    /* 0x28 */ Vector3 m_position;
    /* 0x34 */ Matrix34 m_matrix;
    /* 0x64 */ Vector3 m_hitDir;
    /* 0x70 */ float m_effectTimer;
    /* 0x74 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0x7C */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attack;
    /* 0x84 */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect;
    /* 0x8C */ float m_scale;
    /* 0x90 */ s32 m_state; /* a State */
    /* 0x94 */ float m_delayTimer;
};
CHECK_SIZEOF_GC(Boss::Diablon::Parts::Barrier, 0x98);
CHECK_SIZEOF_PS2(Boss::Diablon::Parts::Barrier, 0xC0);

/* Creates a Boss::Diablon::Parts::Barrier under parent tracking *matrix and returns it (null when
 * the allocation fails). The body part calls it with itself, its m_diablon and a matrix pointer
 * that stays live with the boss. The name, return type and pointer spellings are inferred. */
PartsBase *CreateBarrier(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon,
                         Matrix34 *matrix);

} // namespace Parts
} // namespace Diablon
} // namespace Boss

#endif
