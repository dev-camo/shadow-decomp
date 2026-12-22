/* Game/CommonBomb.cpp (file name from the type name of its task class,
 * "@unnamed@CommonBomb_cpp@::Bomb"): the blast task that fn_801DD0BC and fn_801DD040 create. The
 * task class name comes from RTTI; the names of its methods, members and table are inferred from
 * their use. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The two callbacks of the attack object are boost::function objects built with
 * boost::bind(&Bomb::..., this, _1); their manager, invoker and copy functions come from the boost
 * headers. */
#include "Game/CommonBomb.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/EffectElement.h"
#include "Game/Task.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

namespace {

/* One blast type (placeholder name; member names inferred from their use): the probe radius that
 * the blast reaches at the end of its duration, the duration in the units of the update's dt, and
 * the effect id that the task starts at its position. */
struct UnkBombType_8053D570 {
    /* 0x0 */ float radius;
    /* 0x4 */ float duration;
    /* 0x8 */ int effect;
};
CHECK_SIZEOF(UnkBombType_8053D570, 0xC);

/* The blast types, indexed by the task's m_type without a range check: valid types are 0 through
 * 3 (read in USA (GUPE8P) at 0x801DDC5C by the constructor, 0x801DDB04 by Update and 0x801DD3A8 by
 * UpdateProbeSize).
 * Matching workaround: the original stores the four radii into this table with the unit's start-up
 * function in .ctors (0x801DDDAC), and the rest of each entry is initialised data; a constant
 * initialiser gives no store. UnkStartupFloat_800E2570 stands in for the original initialiser
 * expression, which is unknown. Revisit when the original initialiser is found. */
UnkBombType_8053D570 s_types[4] = {
    {UnkStartupFloat_800E2570(25.0f).value, 0.5f, 15},
    {UnkStartupFloat_800E2570(50.0f).value, 0.5f, 25},
    {UnkStartupFloat_800E2570(100.0f).value, 0.5f, 0},
    {UnkStartupFloat_800E2570(200.0f).value, 0.5f, 789},
};

/* @unnamed@CommonBomb_cpp@::Bomb (class name from RTTI, with Task as its only base): a probe
 * sphere (with an attack object) whose radius grows in proportion to m_time, reaching the type's
 * radius when m_time reaches the type's duration, without a clamp; every update with m_time at or
 * past the duration sets the task's flag 0x01 (finished, inferred). Behaviour inferred. */
class Bomb : public Task {
  public:
    /* Builds the task under parent with the name "CommonBomb", copies *position into m_position,
     * stores type and mask, clears m_time, starts the type's effect at m_position with the zero
     * vector as its second vector (fn_801D2AFC with 0 before the position and after the id; the
     * effect is not kept), then calls CreateProbe with m_position, a copy of owner and value. */
    Bomb(Task *parent, const boost::weak_ptr<CharInfo> &owner, const Fn8040Vector3 *position,
         int type, int mask, float value);
    /* Calls ReleaseProbe before the members are destroyed. */
    virtual ~Bomb();
    /* Adds dt to m_time and sets the task's flag 0x01 (finished, inferred) when m_time is then
     * greater than or equal to the type's duration; then, in either case, calls UpdateProbeSize. */
    virtual void Update(float dt);

    /* Releases the probe when m_probe is not null (through ReleaseProbe), creates a probe sphere
     * at the zero vector with a radius of 0 for owner (fn_800C7EA8 with 0x100000, 0xF, 0 and the
     * zero vector also as arg6) and stores it in m_probe, asks fn_800C4374 for its attack object
     * and keeps it in m_attack. When that locks, passes 4, value, 0x200 and the callbacks
     * fn_801DD1FC and fn_801DD158 to its fn_80054DD0. Then, in either case, moves the probe to
     * *position and calls UpdateProbeSize. The probe pointer is not tested for null before that
     * move (USA (GUPE8P) 0x801DD93C): this relies on fn_800C7EA8 returning a probe. */
    void CreateProbe(const Fn8040Vector3 *position, boost::weak_ptr<CharInfo> owner, float value);
    /* Resets m_probe when it is not null. */
    void ReleaseProbe();
    /* When m_probe is not null, passes m_time * radius / duration of the type to the probe's
     * SetSize (with -2, 0 and 0). The duration is not tested for zero (the division at USA
     * (GUPE8P) 0x801DD3E0); every entry of s_types has 0.5. */
    void UpdateProbeSize();
    /* The attack object's first callback (see CreateProbe). When param's field_0x8 has not expired
     * and locks, and that attack object's m_owner has not expired and locks, stores the owner's
     * position minus m_position in field_0x34 and 100 in field_0x4C. Then it returns without
     * further change when bit 2 of m_mask is set and the owner's word at 0x5C is 4, when bit 1 is
     * set and the word is 3, or when bit 0 is set and the word is 1 or 6; otherwise it stores 1 in
     * field_0x30. */
    void fn_801DD1FC(AttackCallbackParam &param);
    /* The attack object's second callback (see CreateProbe): when param's field_0x54 is 1 and
     * m_attack locks, passes a copy of param's field_0x8 to the attack object's fn_800532F8. */
    void fn_801DD158(AttackCallbackParam &param);

    /* 0x28 */ boost::shared_ptr<CharaColliBase> m_probe;
    /* 0x30 */ boost::weak_ptr<CharaColliAttack> m_attack;
    /* 0x38 */ Fn8040Vector3 m_position;
    /* 0x44 */ float m_time; /* the sum of the dt values of the updates */
    /* 0x48 */ int m_type;   /* an index into s_types */
    /* Tested against the word at 0x5C of the owner of the attack object in the callback
     * parameter's field_0x8. */
    /* 0x4C */ int m_mask;

  private:
    /* Reconstruction safeguard: the attack object keeps callbacks bound to this object's address,
     * and Task's constructor links the task into its parent's children; a member-wise copy would
     * keep both. */
    Bomb(const Bomb &);
    Bomb &operator=(const Bomb &);
};
CHECK_SIZEOF(Bomb, 0x50);

Bomb::Bomb(Task *parent, const boost::weak_ptr<CharInfo> &owner, const Fn8040Vector3 *position,
           int type, int mask, float value)
    : Task(parent), m_position(*position), m_type(type), m_mask(mask) {
    m_name = "CommonBomb";
    m_time = 0.0f;

    Fn8040Vector3 vector(0.0f, 0.0f, 0.0f);

    fn_801D2AFC(0, m_position, &vector, s_types[m_type].effect, 0);
    CreateProbe(&m_position, owner, value);
}

Bomb::~Bomb() {
    ReleaseProbe();
}

void Bomb::Update(float dt) {
    m_time += dt;
    if (m_time >= s_types[m_type].duration) {
        m_flags |= 1;
    }
    UpdateProbeSize();
}

void Bomb::CreateProbe(const Fn8040Vector3 *position, boost::weak_ptr<CharInfo> owner,
                       float value) {
    UnkWorld_80021B08 *world = WorldSingleton::Instance();

    if (m_probe.get() != 0) {
        ReleaseProbe();
    }

    m_probe = fn_800C7EA8(world, lbl_805E07A0, 0.0f, 0x100000, 0xF, 0, owner, lbl_805E07A0);
    m_attack = fn_800C4374(world, m_probe);

    boost::shared_ptr<CharaColliAttack> attack(m_attack.lock());

    if (attack.get() != 0) {
        attack->fn_80054DD0(4, value, 0x200,
                            AttackCallback(boost::bind(&Bomb::fn_801DD1FC, this, _1)),
                            AttackCallback(boost::bind(&Bomb::fn_801DD158, this, _1)));
    }

    m_probe->SetPosition(*position);
    UpdateProbeSize();
}

void Bomb::ReleaseProbe() {
    if (m_probe.get() != 0) {
        m_probe.reset();
    }
}

void Bomb::UpdateProbeSize() {
    if (m_probe.get() != 0) {
        m_probe->SetSize(m_time * s_types[m_type].radius / s_types[m_type].duration, -2, 0.0f,
                         0.0f);
    }
}

void Bomb::fn_801DD1FC(AttackCallbackParam &param) {
    if (!param.field_0x8.expired()) {
        boost::shared_ptr<CharaColliAttack> attack;

        attack = param.field_0x8.lock();
        if (attack.get() != 0 && !attack->m_owner.expired()) {
            boost::shared_ptr<CharInfo> owner(attack->m_owner.lock());

            if (owner.get() != 0) {
                param.field_0x34 = owner->m_position - m_position;
                param.field_0x4C = 100.0f;

                s32 owner_word = owner->field_0x5C;

                if ((m_mask & 4) && owner_word == 4) {
                    return;
                }
                if ((m_mask & 2) && owner_word == 3) {
                    return;
                }
                if ((m_mask & 1) && (owner_word == 1 || owner_word == 6)) {
                    return;
                }
                param.field_0x30 = 1;
            }
        }
    }
}

void Bomb::fn_801DD158(AttackCallbackParam &param) {
    boost::shared_ptr<CharaColliAttack> attack;

    switch (param.field_0x54) {
    case 1:
        attack = m_attack.lock();
        if (attack.get() != 0) {
            attack->fn_800532F8(param.field_0x8);
        }
        break;
    }
}

} // namespace

void fn_801DD0BC(const Fn8040Vector3 *position, int type, int mask, float value) {
    new Bomb(UnkTaskManager_8001C4F8::Instance()->GetLayer(11), boost::weak_ptr<CharInfo>(),
             position, type, mask, value);
}

void fn_801DD040(const boost::weak_ptr<CharInfo> &owner, const Fn8040Vector3 *position, int type,
                 int mask, float value) {
    new Bomb(UnkTaskManager_8001C4F8::Instance()->GetLayer(11), owner, position, type, mask, value);
}
