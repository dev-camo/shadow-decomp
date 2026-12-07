/* Heat barrier effect task (USA (GUPE8P) 0x8033FBA0..0x8034064C; file name and anonymous
 * HeatEffect class name from RTTI at 0x80510D70). */
#include "Game/PlayerBarrierHeatEffect.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/CharInfo.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerOption.h"
#include "Game/Task.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

struct UnkHitList_803555CC;

extern "C" {
/* Returns a weak pointer to the attack object owned by player's field_0x248 (USA 0x800959B0;
 * requires obj non-null). */
boost::weak_ptr<CharaColliAttack> fn_800959B0(UnkObject_80095BD4 *obj);
/* Out-of-line methods of the 0x10-byte hit-cooldown list embedded at HeatEffect+0x40 (USA
 * 0x803555CC..0x8035511C; placeholder names). */
void fn_803555CC(UnkHitList_803555CC *list);
void fn_80355478(UnkHitList_803555CC *list, int dtorFlags);
bool fn_803553E8(UnkHitList_803555CC *list, const boost::weak_ptr<CharaColliAttack> &other);
void fn_803552DC(UnkHitList_803555CC *list, const boost::weak_ptr<CharaColliAttack> &other);
void fn_80355260(UnkHitList_803555CC *list, int step);
void fn_8035511C(UnkHitList_803555CC *list);
}

/* 0x10-byte multi-hit tracking list embedded in HeatEffect (placeholder name; constructed via
 * fn_803555CC and destroyed via fn_80355478). */
struct UnkHitList_803555CC {
    /* 0x00 */ u8 field_0x0[0x10];
};
CHECK_SIZEOF(UnkHitList_803555CC, 0x10);

namespace {

/* Matching workaround: UnkStartupFloat_800E2570 stands in for the original startup float
 * initializer expression (unknown) that stores 20.0f into s_radius in __sinit (same pattern as
 * PlayerBarrierMagnetEffect.cpp and WeaponVacuumPod.cpp). Revisit when the original initializer
 * is identified. */
static float s_radius = UnkStartupFloat_800E2570(20.0f).value;

/* HeatEffect (class name from RTTI): a 0x50-byte Task subclass that sets player flag bit 0x21,
 * creates an attack collision sphere of radius s_radius around the player, tracks recent attack
 * hits in m_hitList (setting param.field_0x30 = 1 when an already-tracked attack hits again), and
 * clears bit 0x21 and releases the probe on destruction. */
class HeatEffect : public Task {
  public:
    /* Requires player, player->field_0x254, and fn_80021B08() to be non-null; fn_800C7EA8 must
     * return a non-null probe (m_collision->SetField0x2C(1) dereferences it immediately without a
     * null check). When m_attack.lock() is non-null, also requires player->field_0x248 to be
     * non-null for fn_800959B0. Binds raw `this` pointers into CharaColliAttack's callbacks, so
     * attack dispatch must stop before teardown starts (resetting m_collision leaves any
     * externally retained attack alive while ~HeatEffect() destroys m_hitList and this task). */
    HeatEffect(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player);
    /* Requires m_player non-null (clears bit 0x21 in m_player->field_0xA8 without a null check).
     * Attack dispatch must stop before ~HeatEffect() runs, since DestroyCollision() only releases
     * this task's probe reference and ~HeatEffect() then destroys m_hitList accessed by
     * OnAttack(). */
    virtual ~HeatEffect();

    /* Updates the probe position from m_player->field_0x230->fn_800AA760(1) if both motion and
     * probe are non-null (dereferences fn_800AA760(1) without a null check), then steps and prunes
     * m_hitList. Requires m_player non-null. */
    virtual void Update(float /*dt*/);

  private:
    /* Callback invoked on attack contact (name inferred): marks param.field_0x30 = 1 if
     * param.field_0x8 is already tracked in m_hitList, then records param.field_0x8. */
    void OnAttack(AttackCallbackParam &param);
    /* Second attack callback (name inferred); no-op. */
    void OnHit(AttackCallbackParam &param);
    /* Creates the attack probe and registers callbacks (name inferred). */
    void CreateCollision();
    /* Releases m_collision if non-null (name inferred). */
    void DestroyCollision();
    /* Copies motion record 1's position into m_collision if both are non-null (name inferred). */
    void UpdateCollisionPosition();

    /* 0x28 */ boost::shared_ptr<Player::PlayerBase> m_player;
    /* 0x30 */ boost::shared_ptr<CharaColliBase> m_collision;
    /* 0x38 */ boost::weak_ptr<CharaColliAttack> m_attack;

  public:
    /* 0x40 */ UnkHitList_803555CC m_hitList;
};
CHECK_SIZEOF(HeatEffect, 0x50);
CHECK_OFFSETOF(HeatEffect, m_hitList, 0x40);

HeatEffect::HeatEffect(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player)
    : Task(parent), m_player(player), m_collision(), m_attack() {
    fn_803555CC(&m_hitList);
    m_name = "HeatEffect";
    CreateCollision();
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0x21);
}

HeatEffect::~HeatEffect() {
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x21);
    DestroyCollision();
    fn_80355478(&m_hitList, -1);
}

void HeatEffect::Update(float /*dt*/) {
    UpdateCollisionPosition();
    fn_80355260(&m_hitList, 1);
    fn_8035511C(&m_hitList);
}

void HeatEffect::OnAttack(AttackCallbackParam &param) {
    if (!param.field_0x8.expired()) {
        if (fn_803553E8(&m_hitList, param.field_0x8)) {
            param.field_0x30 = 1;
        }
        fn_803552DC(&m_hitList, param.field_0x8);
    }
}

void HeatEffect::OnHit(AttackCallbackParam & /*param*/) {}

void HeatEffect::CreateCollision() {
    UnkWorld_80021B08 *world = fn_80021B08();
    m_collision = fn_800C7EA8(world, &lbl_805E07A0, 0x40000, 3, 0,
                              m_player->field_0x254->fn_800AADA4(1), &lbl_805E07A0, s_radius);
    m_collision->SetField0x2C(1);
    m_attack = fn_800C4374(world, m_collision).lock();
    boost::shared_ptr<CharaColliAttack> attack = m_attack.lock();
    if (attack.get() != 0) {
        attack->fn_80054DD0(3, 1.0f, 0x200, boost::bind(&HeatEffect::OnAttack, this, _1),
                            boost::bind(&HeatEffect::OnHit, this, _1));
        attack->fn_800532F8(fn_800959B0(m_player->field_0x248));
    }
}

void HeatEffect::DestroyCollision() {
    if (m_collision.get() != 0) {
        m_collision.reset();
    }
}

void HeatEffect::UpdateCollisionPosition() {
    Player::PlayerMotion *motion = m_player->field_0x230;
    if (motion != 0 && m_collision.get() != 0) {
        Player::UnkMotionRecord_800AAB74 *rec = motion->fn_800AA760(1);
        m_collision->SetPosition(&rec->field_0x4);
    }
}

} // namespace

/* Factory for HeatEffect (USA (GUPE8P) 0x8033FBA0). Allocates and attaches a new HeatEffect task
 * to parent via Task(parent); caller owns the task via the Task tree (returns null on outer task
 * allocation failure). When allocation succeeds, requires player, player->field_0x254, and
 * fn_80021B08() to be non-null, requires probe creation via fn_800C7EA8 to succeed (the
 * constructor dereferences the returned probe immediately), and requires player->field_0x248 to
 * be non-null whenever m_attack.lock() succeeds. */
extern "C" Task *fn_8033FBA0(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player) {
    return new HeatEffect(parent, player);
}
