#ifndef GAME_BOSS_DIABLON_DIABLONPARTSBEAM_H
#define GAME_BOSS_DIABLON_DIABLONPARTSBEAM_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Boss/Diablon/Diablon.h"
#include "Game/Boss/Diablon/DiablonPartsBase.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Boss {
namespace Diablon {
namespace Parts {

/* Class name and base from RTTI. Method, member and state names are inferred, as are
 * pointer/reference and const spellings. The factory allocates 0xB8 bytes. */
class Beam : public PartsBase {
  public:
    enum State {
        STATE_START = 0,
        STATE_WAITING = 1,
        STATE_AIM = 100,
        STATE_FIRE = 101,
        STATE_SWEEP = 102,
        STATE_STOP = 200,
        STATE_FINISHED = 201
    };

    Beam(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon, Matrix34 *matrix);
    virtual ~Beam();
    virtual void Update(float dt);
    virtual void OnAction(const Action &action);

    void StartBeam();
    void UpdateMatrix();
    void UpdateTargetPosition();
    void Aim();
    bool Probe(Vector3 &position, Vector3 &hitNormal);
    void CreateAttack();
    void ApplyAttack();
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void StartChargeEffect();
    void StopChargeEffect();
    /* The second vector is supplied by Probe but is unused by this function. */
    void UpdateHitEffect(const Vector3 &position, const Vector3 &hitNormal);
    void StopHitEffect();

    /* 0x24 */ float m_length;
    /* 0x28 */ Vector3 m_direction;
    /* 0x34 */ Vector3 m_position;
    /* 0x40 */ Vector3 m_axis;
    /* 0x4C */ Vector3 m_targetPosition;
    /* 0x58 */ boost::weak_ptr< ::Effect::System::EffectElement> m_beamEffect;
    /* 0x60 */ boost::weak_ptr< ::Effect::System::EffectElement> m_chargeEffect;
    /* 0x68 */ boost::weak_ptr< ::Effect::System::EffectElement> m_hitEffect;
    /* 0x70 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attack;
    /* 0x78 */ Matrix34 *m_sourceMatrix;
    /* 0x7C */ Matrix34 m_matrix;
    /* 0xAC */ float m_elapsed;
    /* 0xB0 */ float m_aimDelay;
    /* 0xB4 */ s32 m_state;
};
CHECK_SIZEOF_GC(Boss::Diablon::Parts::Beam, 0xB8);
CHECK_SIZEOF_PS2(Boss::Diablon::Parts::Beam, 0xF0);

/* Creates the Beam part beneath parent; Body::OnAction passes its matrix for part 5.
 * The name and return type are inferred. Allocation failure returns null. */
PartsBase *CreateBeam(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon,
                      Matrix34 *matrix);

} // namespace Parts
} // namespace Diablon
} // namespace Boss

#endif
