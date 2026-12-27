#ifndef GAME_ENEMYATTACK_H
#define GAME_ENEMYATTACK_H

#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/CharInfo.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The range of a requested attack (name inferred): the range kind and the shape data of that kind,
 * the two values that start a UnkRangeDesc_80037668.
 * Matching workaround: the constructor is an inferred inline member, of which no copy is known. The
 * range lists, which are copied from static templates, have none. BkChaos::fn_8019B408 builds a
 * range inside each request, after the owner's pointer (USA (GUPE8P) 0x802B0060 to 0x802B0078), and
 * passes it by value. The plain form, a local variable whose two members are set before the
 * request, stores them before the owner's pointer is made. Revisit when a release with a
 * copy turns up. */
struct EnemyAttackShape {
    EnemyAttackShape(s32 kind, const void *data) : kind(kind), data(data) {}

    /* 0x0 */ s32 kind;
    /* 0x4 */ const void *data;
};
CHECK_SIZEOF(EnemyAttackShape, 0x8);

/* What an EnemyAttack's owner requests each frame (name inferred): an id that tells the requests
 * apart, an argument for the attack object, the range of the probe and the character info that
 * the probe belongs to. */
struct EnemyAttackParams {
    /* Defined in the struct: BkChaos's file keeps a copy of this constructor (USA (GUPE8P)
     * 0x802B0200) after its first caller there. The shape is taken by value: the caller builds
     * it and passes a copy. */
    EnemyAttackParams(s32 id, int arg, EnemyAttackShape shape,
                      const boost::weak_ptr<CharInfo> &owner)
        : id(id), field_0x4(arg), shape(shape), owner(owner) {}

    /* Compared with EnemyAttack::m_id: a new id makes EnemyAttack create a new probe. */
    /* 0x00 */ s32 id;
    /* 0x04 */ int field_0x4; /* arg2 of the attack object's fn_80054DD0 */
    /* 0x08 */ EnemyAttackShape shape;
    /* 0x10 */ boost::weak_ptr<CharInfo> owner;
};
CHECK_SIZEOF(EnemyAttackParams, 0x18);

/* EnemyAttack (class name from the type name of the boost::bind objects its members make): a
 * reference to a probe and a handle to its attack object, kept while its owner requests the attack
 * every frame.
 *
 * It holds one shared reference to the probe (m_colli) and a weak handle to its attack object
 * (m_attack). Releasing resets that shared reference and does nothing else
 * (CharaColliManager::Release), so it does not show that the probe is destroyed or that the attack
 * object stops calling back. The callbacks are bound to a raw this: the EnemyAttack must stay alive
 * and at one address for every call they get, including calls after a release while another owner
 * still holds the attack object. It is not copyable (a copy would share the probe and the callbacks
 * bound to the original); the user at 0x802ABE8C embeds one at 0x2A8 of its object. */
class EnemyAttack {
  public:
    /* Leaves m_requested uninitialised, as the original does: a Request must come before the
     * first Update unless the storage is known to be zeroed. */
    EnemyAttack();
    ~EnemyAttack();

    /* When params.id differs from the last request's id, drops the probe reference and creates a
     * new probe (ReleaseCollision is called twice, here and in CreateCollision; the second call
     * finds m_colli empty). Then moves the probe to position and marks the attack as requested
     * for this frame (name inferred). A new id must satisfy CreateCollision's
     * requirements, and position must be readable whenever a probe exists. */
    void Request(const EnemyAttackParams &params, const Vector3 *position);
    /* Drops the probe reference (through Reset) when no request came since the last call, and
     * clears the request mark (name inferred). */
    void Update();

  private:
    /* Forgets the request id and drops the probe reference (name inferred). */
    void Reset();
    /* Drops any probe reference, creates a probe whose range is params.shape for params.owner,
     * placed at g_zeroVector with the rotation g_zeroRotation until SetPosition moves it, and, when
     * its attack object exists, gives that object the two callbacks below (name inferred). Requires
     * a supported params.shape.kind with readable data of that kind, and allocations that succeed:
     * CharaColliManager::Create uses its new object (0x800C8768), CharaColliBody::UnkSlot31 reads
     * the range made for it, and CreateAttack receives the new probe without a null test and uses
     * its own allocation (0x800C43E0). The later m_attack test cannot recover from those
     * failures. */
    void CreateCollision(const EnemyAttackParams &params);
    /* Resets m_colli through CharaColliManager::Release when it holds a probe; other holders can
     * keep the probe and its attack object alive (name inferred). */
    void ReleaseCollision();
    /* Moves the probe to position when there is one; the probe copies the vector through the
     * pointer (name inferred). */
    void SetPosition(const Vector3 *position);

    /* The attack object's first callback (name inferred): stores param.field_0x18 minus the
     * position of the owner of param.field_0x0's attack object in param.field_0x34, and sets
     * param.field_0x30 to 1 when the field_0x3C of param.field_0x8's attack object is 2. Both
     * attack objects and that owner are used without a test. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The attack object's second callback (name inferred): when bit 0 of param.field_0x54 is set
     * and m_attack still exists, passes param.field_0x8 to its fn_800532F8. */
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x00 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0x08 */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attack;
    /* The id of the request the probe was made for; -1 when there is none. */
    /* 0x10 */ s32 m_id;
    /* 0x14 */ bool m_requested;

    EnemyAttack(const EnemyAttack &);
    EnemyAttack &operator=(const EnemyAttack &);
};
CHECK_SIZEOF(EnemyAttack, 0x18);

#endif
