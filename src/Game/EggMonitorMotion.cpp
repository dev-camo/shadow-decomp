/* Player::Npc::EggMonitor::MotionImpl (class name from RTTI): motion task for the EggMonitor NPC,
 * which drives five models. File name inferred from the class (it follows the same layout as
 * Game/DoomsEyeMotion.cpp). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/NpcMotion.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_80015A7C.h"
#include "Game/fn_80038E84.h"
#include "Game/fn_804157E8_motion_control.h"

namespace Player {
namespace Npc {
namespace EggMonitor {

class MotionImpl : public NpcMotion {
  public:
    typedef void (MotionImpl::*StateFunction)();

    MotionImpl(Task *parent, const boost::shared_ptr<Npc> &owner) : NpcMotion(parent, owner) {
        m_state = 0;
        for (int i = 0; i < 5; i++) {
            m_models[i] = 0;
        }
        m_preUpdateFn = 0;
        m_postUpdateFn = 0;
    }

    virtual ~MotionImpl();
    virtual void Update(float dt);
    virtual void fn_8006CB7C(int state, float blendTime);
    virtual void UnkSlot3(std::vector<void *> &objects);
    virtual void UnkSlot13();
    virtual void UnkSlot14();
    virtual void fn_801ECD34();

    void fn_801FDA7C(float dt);
    void fn_801FDA20();
    void fn_801FD944();

    /* 0x460 */ int m_state;
    /* 0x464 */ StateFunction m_preUpdateFn;
    /* 0x470 */ StateFunction m_postUpdateFn;
    /* 0x47C */ Unk80015A7C *m_models[5];
};
CHECK_SIZEOF(MotionImpl, 0x490);

struct UnkStateFunctions_805427F4 {
    /* 0x00 */ MotionImpl::StateFunction field_0x0;
    /* 0x0C */ MotionImpl::StateFunction field_0xC;
};
CHECK_SIZEOF(UnkStateFunctions_805427F4, 0x18);

struct UnkMotionState_804EC138 {
    /* 0x00 */ int field_0x0;
    /* 0x04 */ int field_0x4;
    /* 0x08 */ int field_0x8;
    /* 0x0C */ int field_0xC;
    /* 0x10 */ const UnkStateFunctions_805427F4 *field_0x10;
};
CHECK_SIZEOF(UnkMotionState_804EC138, 0x14);

static UnkStateFunctions_805427F4 s_stateFunctions = {&MotionImpl::fn_801FDA20,
                                                      &MotionImpl::fn_801FD944};

/* One value per model, passed to NpcMotion::fn_801FD030, which looks it up with the NPC's
 * resource key through fn_8001277C (meaning unknown). */
static const int s_modelIds[5] = {5, 6, 7, 8, 9};

static const int s_nodeIds[14] = {
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
};

static const UnkMotionState_804EC138 s_motionStates[4] = {
    {0, 1, -1, 0, &s_stateFunctions},
    {1, 1, -1, 0, &s_stateFunctions},
    {46, 2, -1, 0, &s_stateFunctions},
    {48, 0, 0, 0, 0},
};

static inline const UnkMotionState_804EC138 *FindMotionState(int state) {
    const UnkMotionState_804EC138 *entry = s_motionStates;
    while (entry->field_0x0 < 48) {
        if (entry->field_0x0 == state) {
            return entry;
        }
        entry++;
    }
    return &s_motionStates[0];
}

/* NonMatching: the loop's registers differ from the original in 9 words. The original sets the
 * counter to 0 first and copies it into the offset and the stored null (li r29,0; mr r31,r29;
 * mr r30,r29); this code gives the offset its own li, copies the null from it and loads the
 * counter separately, so the counter, offset and address registers are swapped inside the loop.
 * Counter types, loop forms and a reference to the element did not reproduce the original. */
MotionImpl::~MotionImpl() {
    for (int i = 0; i < 5; i++) {
        NpcMotion::fn_801FCFD4(m_models[i]);
        m_models[i] = 0;
    }
    if (field_0x3E8 != 0) {
        fn_8041B884(field_0x3E8);
    }
    field_0x3E8 = 0;
}

void MotionImpl::Update(float dt) {
    PlayerMotion::Update(dt);
    switch (m_state) {
    case 0:
        if (fn_801FD3F0()) {
            m_state = 1;
        }
        break;
    case 1:
        fn_801FDA7C(dt);
        break;
    }
}

/* Preconditions: m_npcOwner must be non-null; the matched s_motionStates entry (or the fallback
 * entry 0 when state is not found before sentinel 48) must have a non-null handler table. */
void MotionImpl::fn_8006CB7C(int state, float blendTime) {
    if (field_0x42C == state) {
        return;
    }

    field_0x428 = field_0x42C;
    field_0x42C = state;
    field_0x430 = blendTime;
    field_0x43C = 1.0f;

    const UnkMotionState_804EC138 *entry = FindMotionState(field_0x42C);
    if (entry->field_0x4 >= 0) {
        field_0x420[0] = entry->field_0x4 + (field_0x3E0 - 1);
        field_0x420[1] = -1;
    }

    m_preUpdateFn = entry->field_0x10->field_0x0;
    m_postUpdateFn = entry->field_0x10->field_0xC;
    field_0x450 = 0;
    m_npcOwner->field_0xB4.Clear();
}

/* While bit 2 of field_0x60 is set, adds the clump of each model; null models and null clumps
 * are skipped. */
void MotionImpl::UnkSlot3(std::vector<void *> &objects) {
    if (field_0x60.Test(2)) {
        for (int i = 0; i < 5; i++) {
            if (m_models[i] != 0) {
                void *clump = m_models[i]->field_0x0;
                if (clump != 0) {
                    objects.push_back(clump);
                }
            }
        }
    }
}

/* Preconditions: m_npcOwner must be non-null; on the active motion-work path (field_0x3E8 != 0),
 * m_npcOwner's state pointer at 0x290 must be non-null because fn_80073908 reads its float at 0x8
 * without a null check; and when fn_80073A20() remains false at the end of the update,
 * m_npcOwner->field_0x278 must be non-null because fn_803563D0 reads its byte at 0x24 immediately. */
/* Each frame it also calls fn_80039B94 with dt and -1.0f for every model whose clump is
 * non-null. */
void MotionImpl::fn_801FDA7C(float dt) {
    field_0x60.Reset(2);
    fn_801FD4AC();
    if (m_npcOwner->fn_80073A20()) {
        return;
    }

    if (field_0x3E8 != 0) {
        Fn8040Vector3 vec = m_npcOwner.get()->fn_8007378C();
        if (m_preUpdateFn != 0) {
            (this->*m_preUpdateFn)();
        }
        fn_801FD1C4(vec);
        fn_80415EA4(field_0x3E8);
        field_0x60.Set(2);

        if (m_npcOwner.get()->fn_80073908() < 1.0f) {
            Fn8040Matrix34 mat = m_npcOwner->fn_80073844();
            for (int i = 0; i < 5; i++) {
                if (m_models[i] != 0) {
                    m_models[i]->fn_80015954(&mat);
                }
            }
        } else {
            for (int i = 0; i < 5; i++) {
                if (m_models[i] != 0) {
                    m_models[i]->fn_800159AC();
                }
            }
        }

        fn_801FD130(vec);
        if (m_postUpdateFn != 0) {
            (this->*m_postUpdateFn)();
        }
    }

    fn_80079860(m_npcOwner.get());
    if (!m_npcOwner->fn_80073A20()) {
        fn_803563D0(m_npcOwner->field_0x278, 2.0f);
    }

    for (int i = 0; i < 5; i++) {
        if (m_models[i] != 0 && m_models[i]->field_0x0 != 0) {
            fn_80039B94(m_models[i]->field_0x0, dt, -1.0f);
        }
    }
}

void MotionImpl::fn_801FDA20() {
    switch (field_0x450) {
    case 0:
        if (field_0x440[0] == field_0x420[0]) {
            fn_800A9F9C(0.0f);
        }
        field_0x450++;
        break;
    }
}

void MotionImpl::fn_801FD944() {
    switch (field_0x450) {
    case 1: {
        const UnkMotionState_804EC138 *entry = FindMotionState(field_0x42C);
        if (entry->field_0x8 >= 0) {
            if (fn_800A9E1C(m_npcOwner)) {
                field_0x420[0] = entry->field_0x8 + (field_0x3E0 - 1);
                field_0x420[1] = -1;
                field_0x450++;
            }
        } else {
            field_0x450++;
        }
        break;
    }
    }
}

void MotionImpl::UnkSlot13() {
    if (field_0x60.Test(3)) {
        field_0x60.Reset(3);
        for (int i = 0; i < 5; i++) {
            if (m_models[i] != 0) {
                fn_80038F94(m_models[i]->field_0x0);
            }
        }
    }
}

void MotionImpl::UnkSlot14() {
    if (!field_0x60.Test(3)) {
        field_0x60.Set(3);
        for (int i = 0; i < 5; i++) {
            if (m_models[i] != 0) {
                fn_80038FC0(m_models[i]->field_0x0);
            }
        }
    }
}

/* Preconditions: m_npcOwner must be non-null and fn_800122D4() must return a valid resource
 * manager. NpcMotion::fn_801FD030 may return null for a model; every other use checks it. */
void MotionImpl::fn_801ECD34() {
    UnkResourceManager_800122D4 *res = fn_800122D4();
    int key = fn_80078C4C(m_npcOwner.get());
    unsigned int motionId = fn_80012684(res, key, 11);
    field_0x3E0 = fn_80012608(res, key, 12);
    field_0x3E8 = fn_8041B908(motionId, 2);
    for (int i = 0; i < 5; i++) {
        m_models[i] = NpcMotion::fn_801FD030(m_npcOwner, field_0x3E8, key, s_modelIds[i]);
    }
    fn_801FD348(s_nodeIds);
}

} // namespace EggMonitor
} // namespace Npc
} // namespace Player

extern "C" Player::Npc::EggMonitor::MotionImpl *
fn_801FD67C(Task *parent, const boost::shared_ptr<Player::Npc::Npc> &owner) {
    return new Player::Npc::EggMonitor::MotionImpl(parent, owner);
}
