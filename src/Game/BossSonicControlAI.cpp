/* The Boss Sonic AI control. The file name and the class's unnamed namespace come from the RTTI
 * name "@unnamed@BossSonicControlAI_cpp@::ControlAI" (USA (GUPE8P) 0x804FA38C), with
 * Player::Control::ControlBase as its only direct base. Member and non-virtual method names are
 * inferred. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/BossSonicControlAI.h"
#include "Game/BossSonic.h"
#include "Game/BossSonicControlRestart.h"
#include "Game/BossSonicDesireBase.h"
#include "Game/CharInfo.h"
#include "Game/Diablon.h"
#include "Game/Npc.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerControl.h"
#include "Game/PlayerController.h"
#include "Game/PlayerTargetBase.h"
#include "Game/UnkDesireManager_80337510.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using Player::PlayerBase;
using Player::Control::ControlBase;
using Player::Control::InitializeArgs;
using Player::Npc::Npc;
using Player::Npc::BossSonic::BossSonicWork;
using Player::Npc::BossSonic::SubControlDodge;
using Player::Npc::BossSonic::SubControlJump;

namespace {

/* ControlAI (class name from RTTI, with Player::Control::ControlBase as its only base): the
 * control with id 2 and name "BossSonicAI", 0x30 bytes. The constructor registers the Move,
 * Attack, CounterAttack and Dodge desires (slots 0 to 3) in the work's desire manager. While
 * active (Update), unless updates are suspended through lbl_8057D6A0, it picks the work's target
 * and, while both the target and the work's field_0x20 are live, runs the desires and acts on the
 * state they leave in the work's field_0x4.field_0x4: 1 turns towards the target, 2 runs to the
 * work's goal point, 3 jumps at the target player's own target, 4 jumps without one and 5 dodges.
 * States 4 and 5 set the state back to 1; state 3 does so only when the target is a PlayerBase.
 * In the same live case, when the character is at y -100 or lower it requests the restart control
 * (id 4).
 *
 * Unchecked contract: m_npc and m_work are never null, the work's field_0x2C (the parameter
 * table) is set, a target PlayerBase's object at 0x24C is live (state 3), and the character's
 * controller at 0x224 is live (the restart request). */
class ControlAI : public ControlBase {
  public:
    ControlAI(const boost::shared_ptr<Npc> &npc, const boost::shared_ptr<BossSonicWork> &work);
    virtual ~ControlAI();
    /* No-op. */
    virtual void fn_8009E1A4(int previousId, const InitializeArgs &args);
    /* No-op. */
    virtual void fn_8009E17C(int nextId);
    virtual void Update(float dt);

    /* Turns towards the work's target (state 1): when the horizontal direction to the target is
     * more than about 20 degrees from the character's facing (dot product below 0.94), sends an
     * AccelerateInputCommand of a tenth of that direction. The argument is not read. */
    void fn_80294AD8(float dt);
    /* Runs towards the work's goal point field_0x30 (state 2) with an AccelerateInputCommand
     * along the horizontal direction, scaled down within 40 units; once closer than the
     * parameter table's field_0xD0 it sets the state to 1. */
    void fn_802949EC();
    /* Updates the work's desires (fn_803370C8). */
    void fn_80294BF0(float dt);
    /* Gives the work's desire manager four slots and registers the Move, Attack, CounterAttack
     * and Dodge desires in slots 0 to 3. */
    void fn_80294C18();

    /* "BossSonicAI", passed to ControlBase (name inferred). */
    static const char *s_name;

    /* 0x14 */ boost::shared_ptr<Npc> m_npc;
    /* Cleared by the constructor and whenever Update takes a new state from the work (meaning
     * unknown; nothing in this file reads it). */
    /* 0x1C */ s32 field_0x1C;
    /* 0x20 */ boost::shared_ptr<BossSonicWork> m_work;
    /* The running SubControlJump task, set and cleared by the task (fn_80337620, fn_80337670). */
    /* 0x28 */ SubControlJump *m_jump;
    /* The running SubControlDodge task, set and cleared by the task (fn_80339A6C), which tests
     * it first. The original constructor does not initialise it (see the constructor). */
    /* 0x2C */ SubControlDodge *m_dodge;
};
CHECK_SIZEOF(ControlAI, 0x30);

const char *ControlAI::s_name = "BossSonicAI";

ControlAI::ControlAI(const boost::shared_ptr<Npc> &npc,
                     const boost::shared_ptr<BossSonicWork> &work)
    : ControlBase(npc, s_name, 2), m_npc(npc), m_work(work) {
    fn_80294C18();
    field_0x1C = 0;
    m_jump = NULL;
#ifndef SHADOW_MATCHING
    //! @bug The original never initialises m_dodge.
    /* USA (GUPE8P) 0x80295148-0x80295154 store only field_0x1C and m_jump, and fn_80339A6C only
     * stores the dodge task when the slot is null. Portable builds clear it. */
    m_dodge = NULL;
#endif
}

ControlAI::~ControlAI() {}

void ControlAI::fn_8009E1A4(int, const InitializeArgs &) {}

void ControlAI::fn_8009E17C(int) {}

void ControlAI::Update(float dt) {
    if (lbl_8057D6A0.field_0xA8.field_0x20 == 0) {
        m_work->fn_8033A5D4();
        if (!m_work->m_target.expired() && !m_work->field_0x20.expired()) {
            fn_80294BF0(dt);
            if (m_work->field_0x4.fn_8033A8CC()) {
                m_work->field_0x4.fn_8033A8B8();
                field_0x1C = 0;
            }
            switch (m_work->field_0x4.GetField0x4()) {
            case 1:
                fn_80294AD8(dt);
                break;
            case 2:
                fn_802949EC();
                break;
            case 3: {
                boost::shared_ptr<PlayerBase> player =
                    boost::dynamic_pointer_cast<PlayerBase>(m_work->m_target.lock());
                if (player) {
                    fn_80337620(&m_jump, m_work, player->field_0x24C->fn_80206574());
                    m_work->field_0x4.SetField0x4(1);
                }
                break;
            }
            case 4:
                fn_80337670(&m_jump, m_work);
                m_work->field_0x4.SetField0x4(1);
                break;
            case 5:
                fn_80339A6C(&m_dodge, m_work);
                m_work->field_0x4.SetField0x4(1);
                break;
            }
            if (m_npc->m_position.y <= -100.0f) {
                m_npc->field_0x224->fn_8009EBA4(InitializeArgs(4));
            }
        }
    }
}

void ControlAI::fn_80294C18() {
    fn_8033735C(&m_work->field_0x28, 4);
    fn_80337328(&m_work->field_0x28, 0, fn_80338394(m_work));
    fn_80337328(&m_work->field_0x28, 1, fn_8033A000(m_work));
    fn_80337328(&m_work->field_0x28, 2, fn_80337BF8(m_work));
    fn_80337328(&m_work->field_0x28, 3, fn_80337FE4(m_work));
}

void ControlAI::fn_80294BF0(float dt) {
    fn_803370C8(&m_work->field_0x28, dt);
}

void ControlAI::fn_80294AD8(float) {
    if (!m_work->m_target.expired()) {
        boost::shared_ptr<CharInfo> target = m_work->m_target.lock();
        Fn8040Vector3 toTarget(target->m_position - m_npc->m_position);
        Fn8040Vector3 forward(fn_800796DC(m_npc.get()));
        toTarget.y = 0.0f;
        fn_8040CE74(&toTarget);
        if (fn_8040CF90(forward, toTarget) < 0.94f) {
            m_npc->fn_801DC980(new AccelerateInputCommand(toTarget * 0.1f, 4));
        }
    }
}

void ControlAI::fn_802949EC() {
    Fn8040Vector3 direction(m_work->field_0x30 - m_npc->m_position);
    direction.y = 0.0f;
    float distance = fn_8040CF50(direction);
    fn_8040CE74(&direction);
    if (distance < 40.0f) {
        fn_8040CE38(&direction, distance / 40.0f);
    }
    if (distance < m_work->field_0x2C->field_0xD0) {
        m_work->field_0x4.SetField0x4(1);
    }
    m_npc->fn_801DC980(new AccelerateInputCommand(direction, 4));
}

} // namespace

ControlBase *fn_8029499C(const boost::shared_ptr<Npc> &npc,
                         const boost::shared_ptr<BossSonicWork> &work) {
    return new ControlAI(npc, work);
}
