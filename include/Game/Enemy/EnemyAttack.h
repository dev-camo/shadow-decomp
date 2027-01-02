#ifndef GAME_ENEMY_ENEMYATTACK_H
#define GAME_ENEMY_ENEMYATTACK_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Common/CharInfo.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The range of a requested attack (name inferred): the range's type and the shape data of that
 * type, the two values that start a RangeDesc. BkChaos::OnMotionEvent builds one inside each
 * request, after the owner's pointer (USA (GUPE8P) 0x802B0060 to 0x802B0078), and passes it by
 * value. Its constructor shows in the PS2 release (SLUS-21261): EnemyAttackParams copies the range
 * there member by member, in general registers (0x58E394 to 0x58E3A0). The same compiler copies a
 * record without a constructor as one block, in floating-point registers. */
struct EnemyAttackShape {
    EnemyAttackShape(s32 type, const void *data) : type(type), data(data) {}

    /* 0x0 */ s32 type;
    /* 0x4 */ const void *data;
};
CHECK_SIZEOF(EnemyAttackShape, 0x8);

/* What an EnemyAttack's owner requests each frame (name inferred): an id that tells the requests
 * apart, the kinds of the attack, the range of the collision object and the character info that the
 * collision object belongs to. */
struct EnemyAttackParams {
    /* Defined in the struct: BkChaos's file keeps a copy of this constructor behind its only caller
     * (USA (GUPE8P) 0x802B0200, PS2 release 0x58E370). The shape and the owner are taken by value:
     * the caller builds them and passes copies. With a const reference to the owner the PS2's
     * compiler expands the constructor, which the release calls. */
    EnemyAttackParams(s32 id, int kindFlags, EnemyAttackShape shape,
                      boost::weak_ptr<CharInfo> owner)
        : id(id), kindFlags(kindFlags), shape(shape), owner(owner) {}

    /* Compared with EnemyAttack::m_id: a new id makes EnemyAttack create a new collision object. */
    /* 0x00 */ s32 id;
    /* 0x04 */ int kindFlags; /* of the attack object */
    /* 0x08 */ EnemyAttackShape shape;
    /* 0x10 */ boost::weak_ptr<CharInfo> owner;
};
CHECK_SIZEOF(EnemyAttackParams, 0x18);

/* EnemyAttack (class name from the type name of the boost::bind objects its members make): a
 * reference to a collision object and a handle to its attack object, kept while its owner requests
 * the attack every frame.
 *
 * It holds one shared reference to the collision object (m_colli) and a weak handle to its attack
 * object (m_attack). Releasing resets that shared reference and does nothing else
 * (CharaColliManager::Release), so it does not show that the collision object is destroyed or that
 * the attack object stops calling back. The callbacks are bound to a raw this: the EnemyAttack must
 * stay alive and at one address for every call they get, including calls after a release while
 * another owner still holds the attack object. It is not copyable (a copy would share the collision
 * object and the callbacks bound to the original). In USA (GUPE8P), BkChaos constructs one at
 * +0x2A8 (0x802B0C50). */
class EnemyAttack {
  public:
    EnemyAttack();
    ~EnemyAttack();

    /* When params.id differs from the last request's id, drops m_colli and creates a new collision
     * object (ReleaseCollision is called twice, here and in CreateCollision; the second call finds
     * m_colli empty). Then moves it to position and marks the attack as requested for this frame
     * (name inferred). A new id must satisfy CreateCollision's requirements, and position must be
     * readable whenever a collision object exists. */
    void Request(const EnemyAttackParams &params, const Vector3 *position);
    /* Drops m_colli (through Reset) when no request came since the last call, and clears the
     * request mark (name inferred). */
    void Update();

  private:
    /* Forgets the request id and drops m_colli (name inferred). */
    void Reset();
    /* Drops m_colli, creates a collision object whose range is params.shape for params.owner,
     * placed at g_zeroVector with the rotation g_zeroRotation until SetPosition moves it, and, when
     * its attack object exists, gives that object the two callbacks below (name inferred). Requires
     * a supported params.shape.type with readable data of that type, and allocations that succeed:
     * CharaColliManager::Create uses its new object (0x800C8768),
     * CharaColliBody::UpdateBoundingRadius reads the range made for it, and CreateAttack receives
     * the new collision object without a null test and uses its own allocation (0x800C43E0). The
     * later m_attack test cannot recover from those failures. */
    void CreateCollision(const EnemyAttackParams &params);
    /* Resets m_colli through CharaColliManager::Release when it holds a collision object; other
     * holders can keep that object and its attack object alive (name inferred). */
    void ReleaseCollision();
    /* Moves the collision object to position when there is one; it copies the vector through the
     * pointer (name inferred). */
    void SetPosition(const Vector3 *position);

    /* The attack's callback before a hit (name inferred): stores param.m_point minus the position
     * of the owner of param.m_attacker in param.m_direction, and sets param.m_isCancelled when
     * param.m_defender is a player who attacks (m_defense is 2). Both attack objects and that owner
     * are used without a test. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The attack's callback after a hit (name inferred): when param.m_result has
     * ATTACK_RESULT_FLAG_HIT and m_attack still exists, passes param.m_defender to its AddHit. */
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x00 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0x08 */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attack;
    /* The id of the request the collision object was made for; -1 when there is none. */
    /* 0x10 */ s32 m_id;
    /* 0x14 */ bool m_requested;

    EnemyAttack(const EnemyAttack &);
    EnemyAttack &operator=(const EnemyAttack &);
};
CHECK_SIZEOF(EnemyAttack, 0x18);

#endif
