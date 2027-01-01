#ifndef GAME_GADGET_CYBER_ELECSECURITYCODE_H
#define GAME_GADGET_CYBER_ELECSECURITYCODE_H

#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/Target.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rwcore.h"
#include "layout_check.h"

class ElecSecurityCodeGenerator;

/* ElecSecurityCode (class name from RTTI): the objects that an ElecSecurityCodeGenerator keeps in
 * its list and updates. A code shows the SECURITY.BIN model entry of its type and grows in, then
 * chases the nearest character info until an attack hits it (OnDamage). A large or a medium code
 * then creates two codes of the next smaller type on either side of it, which first fly apart
 * before they chase; a small code shows a break effect instead. Either way the generator deletes
 * the code (behaviour inferred). Method names marked "(name inferred)" are not original. It has no
 * virtual functions. */
class ElecSecurityCode {
  public:
    /* The values of m_type (names inferred from the radius in Move: 15, 10 and 7.5). Each is also
     * the number of a model entry in SECURITY.BIN: "security1", "security2" and "security3". */
    enum Type { TYPE_LARGE = 0, TYPE_MEDIUM = 1, TYPE_SMALL = 2 };

    /* The values of m_state (names inferred from what each state does). Nothing stores
     * STATE_UNUSED_3. */
    enum State {
        STATE_GROWING = 0,
        STATE_CHASING = 1,
        STATE_HIT = 2, /* the next update splits or breaks the code */
        STATE_UNUSED_3 = 3
    };

    /* The side of the nearest character info's direction to which MoveApart turns a code that a
     * split created (names inferred). */
    enum SplitSide { SPLIT_SIDE_NONE = 0, SPLIT_SIDE_RIGHT = 1, SPLIT_SIDE_LEFT = 2 };

    /* The generator passes SPLIT_SIDE_NONE; a code that splits passes the two sides. rotation is a
     * reference: a splitting code passes ForwardToAngles's result temporary directly, evaluated
     * after the allocation. */
    ElecSecurityCode(s32 type, const Vector3 &position, ElecSecurityCodeGenerator *generator,
                     const Angle2 &rotation, SplitSide splitSide);
    ~ElecSecurityCode();
    /* Advances the code by dt; false once it is done (behaviour inferred from the generator, which
     * then deletes it; name inferred). */
    bool Update(float dt);

    /* The damage callback (name inferred, as GiantLantern's): in STATE_CHASING, an attack gets
     * ATTACK_RESULT_DESTROYED and the code enters STATE_HIT; otherwise the attack is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The attack's callback before a hit: stores the character info's velocity, normalised, in
     * param's m_direction and its length in m_speed; for a zero length, (0, 1, 0) and 1. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The attack's callback after a hit; it does nothing. */
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Starts the effect of model entry 9 at the character info (name inferred, as ElecFireWall's).
     */
    void ShowBreakEffect();
    /* Finds the frames of the type's three model parts and turns them about their y axes at
     * different speeds (name inferred). */
    void RotateParts(float dt);
    /* Places the model at the character info with its yaw and the scale, and moves the target
     * above it (name inferred). */
    void UpdateModelMatrix();
    /* Advances the character info's position and velocity (IntegrateMotion), then moves a sphere of
     * the type's radius from the old position to the new one through MoveSphereThroughCollision,
     * with IsObstacle as the filter (name inferred). */
    void Move(float dt);
    /* STATE_GROWING of a code created by a split: sets the heading 0.85 pi to the right or left
     * (m_splitSide) of the direction of the nearest character info, copies that character info's
     * acceleration to the code's own and, unless the two positions coincide, adds a component of 75
     * along the heading (name inferred). */
    void MoveApart(float dt);
    /* STATE_CHASING: turns the heading towards the nearest character info by at most a fixed step,
     * copies that character info's acceleration to the code's own and, unless the two positions
     * coincide, adds a component of 50 along the heading (name inferred). */
    void Chase(float dt);

    /* 0x000 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x008 */ GadgetModelInfo *m_model;
    /* 0x00C */ boost::shared_ptr<Target> m_target;
    /* 0x014 */ s32 m_type; /* Type */
    /* 0x018 */ State m_state;
    /* The time in STATE_GROWING: dt is added each update; the scale follows it up to 1, where the
     * code enters STATE_CHASING. */
    /* 0x01C */ float m_time;
    /* Grows from (0, 3, 0) to (1, 1, 1) in STATE_GROWING. */
    /* 0x020 */ Vector3 m_scale;
    /* The frames of the type's model parts and copies of their matrices, taken when they are
     * found; RotateParts turns each by its angle and applies the copy after it. */
    /* 0x02C */ RwFrame *m_partFrames[3];
    /* 0x038 */ RwMatrix m_partMatrices[3];
    /* 0x0F8 */ float m_partAngles[3];
    /* The generator passed to the constructor; a code that splits adds the new codes to this
     * generator's list and sets the generator's m_breaker. */
    /* 0x104 */ ElecSecurityCodeGenerator *m_generator;
    /* The pitch and the yaw that the code moves along (inferred). */
    /* 0x108 */ Angle2 m_rotation;
    /* 0x110 */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attack;
    /* 0x118 */ SplitSide m_splitSide;
};
CHECK_SIZEOF_GC(ElecSecurityCode, 0x11C);
CHECK_SIZEOF_PS2(ElecSecurityCode, 0x130);

#endif
