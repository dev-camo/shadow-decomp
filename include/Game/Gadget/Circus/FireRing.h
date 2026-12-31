#ifndef GAME_GADGET_CIRCUS_FIRERING_H
#define GAME_GADGET_CIRCUS_FIRERING_H

#include "Game/Gadget/Gadget.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/System/BitSet.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace FireRing {

/* FireRing::FireRing (class name from RTTI; the gadget's descriptor is "FIRE_RING"): a ring that
 * shows the FIRERING.BIN model and has two collision objects, offset by (0, 0, 14) and (0, 0, -14).
 * A character that touches one collision object and then the other has passed through the ring: the
 * ring sends it the command for five rings (SendGetItemCommand), shows that number
 * (Gong::CSD::GongCSD) and finishes once m_timer, set to 0.5, has counted down. Some attacks finish
 * it too (see OnDamage). Behaviour inferred; method names marked "(name inferred)" are not
 * original. */
class FireRing : public Gadget {
  public:
    /* The values of m_state (names inferred). */
    enum State {
        STATE_START = 0,
        STATE_WAITING = 1,
        STATE_PASSED = 2,   /* the next update sends the command for the rings */
        STATE_FINISHING = 3 /* until m_timer has run out */
    };

    /* Bits of m_passFlags (names inferred). */
    enum PassFlag {
        FLAG_FROM_A = 0, /* the character touched the collision object of m_charCollisionA first */
        FLAG_FROM_B = 1, /* the character touched the collision object of m_charCollisionB first */
        FLAG_PASSING = 2 /* set together with one of the others; m_character is the character */
    };

    FireRing(Task *parent, SetAdapter *owner);
    virtual ~FireRing();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests FIRERING.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position and rotation into the character info, returns to STATE_START and
     * clears the timer and the pass flags (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info's position, turned by its rotation (name inferred). */
    void UpdateModelMatrix();
    /* The damage callback of the model's part "ring" (name inferred). In STATE_WAITING, a Chaos
     * Blast, or an attack whose attack object no longer exists, starts STATE_FINISHING and gets
     * ATTACK_RESULT_DESTROYED. Every other attack is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The collision callbacks of m_charCollisionA and m_charCollisionB (names inferred): with a
     * character in the hits, the first touch sets the flag of that side with FLAG_PASSING and
     * remembers the character; a touch after one on the other side enters STATE_PASSED. */
    void OnHitA(ColliDetectArgs &args);
    void OnHitB(ColliDetectArgs &args);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* Of the collision objects offset by (0, 0, 14) and (0, 0, -14). */
    /* 0x40 */ boost::shared_ptr<GadgetCharCollision> m_charCollisionA;
    /* 0x48 */ boost::shared_ptr<GadgetCharCollision> m_charCollisionB;
    /* 0x50 */ boost::weak_ptr<CharInfo> m_character; /* the character that touched either first */
    /* 0x58 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x60 */ State m_state;
    /* 0x64 */ float m_timer;
    /* 0x68 */ BitSet32 m_passFlags; /* PassFlag bits */
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(FireRing, 0x70);

} // namespace FireRing

#endif
