#ifndef GAME_BOSS_DIABLON_DIABLONPARTSBOMB_H
#define GAME_BOSS_DIABLON_DIABLONPARTSBOMB_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Boss/Diablon/Diablon.h"
#include "Game/Boss/Diablon/DiablonPartsBase.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Boss {
namespace Diablon {
namespace Parts {

/* Boss::Diablon::Parts::Bomb (class name from RTTI, with PartsBase as its only base): a part that
 * CreateBomb creates at the translation of the matrix it is given. When its first update finds it
 * still in STATE_START (the constructor's state), it starts an effect with m_matrix as its matrix
 * source (kept in m_effect), a sound that follows the diablon's position, and a second effect that
 * it does not keep; a TYPE_BOMB_EXPLODE or TYPE_BOMB_END action that arrives before that update
 * changes the state (other kinds are ignored), and the update then takes the explode or stop case
 * instead. A TYPE_BOMB_EXPLODE action received before STATE_EXPLODE makes the next update explode
 * the bomb: it creates a collision sphere with an attack object, and the following updates grow the
 * radius towards the diablon's parameter. A TYPE_BOMB_END action received before STATE_STOP makes
 * the next update stop the effect and the sound, and the update after that stores 1 in m_finished
 * (whether or not the bomb exploded). Behaviour inferred; method and member names are inferred
 * unless they are placeholders, and so are the parameters' pointer, reference and const
 * spellings. */
class Bomb : public PartsBase {
  public:
    /* The values of m_state (names inferred); no other value is stored. */
    enum State {
        STATE_START = 0,
        STATE_WAITING = 1,
        STATE_EXPLODE = 100,
        STATE_GROWING = 101,
        STATE_STOP = 200,
        STATE_FINISHED = 201
    };

    /* Builds the PartsBase under parent with the name "Bomb", sets m_position to the translation of
     * *matrix (GetTranslation), m_radius to s_startRadius and enters STATE_START. */
    Bomb(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon, Matrix34 *matrix);
    /* Calls StopEffect before the members are destroyed. */
    virtual ~Bomb();
    /* First the state:
     * - STATE_START: StartEffect, then StartGroundEffect, then enters STATE_WAITING.
     * - STATE_EXPLODE: Explode, then enters STATE_GROWING.
     * - STATE_GROWING: with the diablon's m_params, adds dt * (bombMaxRadius - s_startRadius) /
     *   bombGrowDuration to m_radius, then replaces m_radius by bombMaxRadius unless m_radius is
     *   less (Min; a NaN radius is replaced too). The state does not change.
     * - STATE_STOP: StopEffect, then enters STATE_FINISHED.
     * - STATE_FINISHED: stores 1 in m_finished and returns, in every update in this state.
     * Then, in every state but STATE_FINISHED, UpdateMatrix and UpdateColli. */
    virtual void Update(float dt);
    /* TYPE_BOMB_EXPLODE enters STATE_EXPLODE when m_state is less than STATE_EXPLODE; TYPE_BOMB_END
     * enters STATE_STOP when m_state is less than STATE_STOP. Other kinds are ignored. The next
     * Update acts on the new state. */
    virtual void OnAction(const Action &action);

    /* The attack's callback after a hit (see Explode); it does nothing. */
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The attack's callback before a hit (see Explode): stores the normalised direction from the
     * diablon's position to param's m_point in m_direction (the zero vector when that difference is
     * too short to normalise), and 1 in m_speed and m_damage. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* When m_colli is not null, moves it to m_position and passes m_radius to its SetSize (with 0,
     * 0 and -2). */
    void UpdateColli();
    /* Creates a collision sphere at the zero vector with a radius of 0 for the diablon
     * (CreateSphere with 0x40000, CULLING_GROUP_ENEMY_ATTACK and 0) and stores it in m_colli;
     * UpdateColli moves and sizes it later. When m_colli is not null, sets its m_wantsHitInfo, asks
     * CreateAttack for its attack object and keeps it in m_attack; when that locks, makes it a
     * laser with the strength 4, the damage 1 and the callbacks OnHitBefore and OnHitAfter
     * (SetAttack) and stores the diablon in its m_owner. Then, in either case, stops m_sound,
     * requests SE_ZE052_ELECEXPL at the diablon's position (AudioManager::Play plays nothing when
     * its sound setup returns null) and makes the pads vibrate, more weakly the farther the
     * character is from there. */
    void Explode();
    /* Asks the diablon's Effect for DIABLON_EFFECT_EBALL_RING (RequestEffect) and, when it locks,
     * passes a matrix with the identity rotation and the translation (m_position.x, 0,
     * m_position.z) to SetBaseMatrix; the effect is not kept. */
    void StartGroundEffect();
    /* Sets m_matrix to the identity rotation with the translation m_position, then scales its
     * rotation columns by m_radius / s_baseRadius. */
    void UpdateMatrix();
    /* When m_effect has not expired, requests the effect to stop through the locked pointer (which
     * is not tested for null) and resets m_effect; then, in either case, stops m_sound. */
    void StopEffect();
    /* Asks the diablon's Effect for DIABLON_EFFECT_EBALL (RequestEffect, which keeps m_matrix as
     * the effect's matrix source when the effect locks) and keeps it in m_effect, then starts
     * SE_ZE051_CHARGING_LP following the diablon's position, with this part as its owner, and keeps
     * its handle in m_sound. */
    void StartEffect();

    /* 0x24 */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect;
    /* 0x2C */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0x34 */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attack;
    /* 0x3C */ AudioLoopHandle m_sound;
    /* 0x58 */ Matrix34 m_matrix;
    /* 0x88 */ Vector3 m_position;
    /* 0x94 */ float m_radius;
    /* 0x98 */ s32 m_state; /* a State */
};
CHECK_SIZEOF_GC(Boss::Diablon::Parts::Bomb, 0x9C);
CHECK_SIZEOF_PS2(Boss::Diablon::Parts::Bomb, 0xD0);

/* Creates a Boss::Diablon::Parts::Bomb under parent at the translation of *matrix and returns it
 * (null when the allocation fails). The body part's OnAction calls it for one action kind, passing
 * itself, its m_diablon and the matrix that its GetFrameMatrix returns for 8, and discards the
 * result. The name, return type and pointer spellings are inferred. */
PartsBase *CreateBomb(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon,
                      Matrix34 *matrix);

} // namespace Parts
} // namespace Diablon
} // namespace Boss

#endif
