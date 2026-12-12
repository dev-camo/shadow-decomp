/* Player::Npc::Bee::MotionImpl (class name from RTTI): motion task for the Bee NPC, with one
 * model, a hand task and a feather task (Game/BeeFeather.cpp). File name inferred from the class.
 * It follows Game/EspioMotion.cpp with the state function pointers first (0x464 and 0x470), then
 * the model, the hand task and the feather task; it has two motion states, and its threshold
 * function has three bands.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/BeeMotion.h"

#include "Game/BeeFeather.h"
/* Matching workaround: CharaColliBaseCharInfo.h is included for the CharaColliBase RTTI data that
 * its never-called stand-in function emits at the start of .rodata, .data and .sdata (0x804EFFE8,
 * 0x80545560, 0x805E97B0 in USA (GUPE8P)), as in TVehicleCamera.cpp; without it those three are
 * missing. This file does not use CharaColliBase directly. Revisit when the original inline
 * function behind that RTTI data is found. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/NpcHand.h"
#include "Game/NpcMotion.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_80015A7C.h"
#include "Game/fn_80038E84.h"
#include "Game/fn_804157E8_motion_control.h"

namespace Player {
namespace Npc {
namespace Bee {

class MotionImpl : public NpcMotion {
  public:
    typedef void (MotionImpl::*StateFunction)();

    MotionImpl(Task *parent, const boost::shared_ptr<Npc> &owner) : NpcMotion(parent, owner) {
        m_state = 0;
        m_model = 0;
        m_hand = 0;
        m_feather = 0;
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

    void fn_80219524(float dt);
    void fn_802194C8();
    void fn_802193EC();
    void fn_802192D8();
    /* 0x460 */ int m_state;
    /* 0x464 */ StateFunction m_preUpdateFn;
    /* 0x470 */ StateFunction m_postUpdateFn;
    /* 0x47C */ Unk80015A7C *m_model;
    /* 0x480 */ NpcHand *m_hand;
    /* 0x484 */ Feather *m_feather;
};
CHECK_SIZEOF(MotionImpl, 0x488);

struct UnkStateFunctions_80545584 {
    /* 0x00 */ MotionImpl::StateFunction field_0x0;
    /* 0x0C */ MotionImpl::StateFunction field_0xC;
};
CHECK_SIZEOF(UnkStateFunctions_80545584, 0x18);

struct UnkMotionState_804F0064 {
    /* 0x00 */ int field_0x0;
    /* 0x04 */ int field_0x4;
    /* 0x08 */ int field_0x8;
    /* 0x0C */ int field_0xC;
    /* 0x10 */ const UnkStateFunctions_80545584 *field_0x10;
};
CHECK_SIZEOF(UnkMotionState_804F0064, 0x14);

static UnkStateFunctions_80545584 s_stateFunctions = {&MotionImpl::fn_802194C8,
                                                      &MotionImpl::fn_802193EC};
static UnkStateFunctions_80545584 s_thresholdFunctions = {&MotionImpl::fn_802192D8, 0};

/* Pairs of ids that the hand task looks up with the NPC's resource key (meaning unknown). */
static const int s_handIds[2][2] = {{4, 6}, {5, 7}};

static const int s_nodeIds[14] = {
    -1, -1, -1, 24, 24, 28, 28, -1, -1, -1, -1, -1, 1100, -1,
};

static const UnkMotionState_804F0064 s_motionStates[3] = {
    {0, -1, -1, 0, &s_thresholdFunctions},
    {46, 10, -1, 0, &s_stateFunctions},
    {48, 0, 0, 0, 0},
};

/* The motion pairs that fn_802192D8 chooses by the value at 0x438: below 1, below 2 and the rest
 * (meanings unknown). The fourth row is zero and never read. */
static const int s_thresholdMotions[4][2] = {{8, 12}, {12, 11}, {11, 13}};

static inline const UnkMotionState_804F0064 *FindMotionState(int state) {
    const UnkMotionState_804F0064 *entry = s_motionStates;
    while (entry->field_0x0 < 48) {
        if (entry->field_0x0 == state) {
            return entry;
        }
        entry++;
    }
    return &s_motionStates[0];
}

/* The hand and feather tasks are created with this task as their parent; this destructor does not
 * delete them, and Task::~Task only unlinks this task from its own parent. */
MotionImpl::~MotionImpl() {
    NpcMotion::fn_801FCFD4(m_model);
    m_model = 0;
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
        fn_80219524(dt);
        break;
    }
}

/* Precondition: m_npcOwner must be non-null. A state that is not in s_motionStates before the
 * sentinel 48 uses entry 0 (state 0). */
void MotionImpl::fn_8006CB7C(int state, float blendTime) {
    if (field_0x42C == state) {
        return;
    }

    field_0x428 = field_0x42C;
    field_0x42C = state;
    field_0x430 = blendTime;
    field_0x43C = 1.0f;

    const UnkMotionState_804F0064 *entry = FindMotionState(field_0x42C);
    if (entry->field_0x4 >= 0) {
        field_0x420[0] = entry->field_0x4 + (field_0x3E0 - 1);
        field_0x420[1] = -1;
    }

    m_preUpdateFn = entry->field_0x10->field_0x0;
    m_postUpdateFn = entry->field_0x10->field_0xC;
    field_0x450 = 0;
    m_npcOwner->field_0xB4.Clear();
    if (m_hand != 0) {
        m_hand->fn_80070CAC(entry->field_0xC);
    }
}

/* Precondition: whenever bit 2 of field_0x60 is set (by fn_80219524), m_model must be non-null. */
void MotionImpl::UnkSlot3(std::vector<void *> &objects) {
    if (field_0x60.Test(2)) {
        void *clump = m_model->field_0x0;
        objects.push_back(clump);
        if (m_hand != 0) {
            m_hand->fn_80070CD0(objects);
        }
        if (m_feather != 0) {
            m_feather->fn_8032D1BC(objects);
        }
    }
}

/* Preconditions: m_npcOwner must be non-null; on the active motion-work path (field_0x3E8 != 0),
 * m_npcOwner's state pointer at 0x290 must be non-null because fn_80073908 reads its float at 0x8
 * without a null check; and when fn_80073A20() remains false at the end of the update,
 * m_npcOwner->field_0x278 must be non-null because fn_803563D0 reads its byte at 0x24 immediately. */
void MotionImpl::fn_80219524(float dt) {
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
            if (m_model != 0) {
                m_model->fn_80015954(&mat);
            }
        } else {
            if (m_model != 0) {
                m_model->fn_800159AC();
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
}

void MotionImpl::fn_802194C8() {
    switch (field_0x450) {
    case 0:
        if (field_0x440[0] == field_0x420[0]) {
            fn_800A9F9C(0.0f);
        }
        field_0x450++;
        break;
    }
}

void MotionImpl::fn_802193EC() {
    switch (field_0x450) {
    case 1: {
        const UnkMotionState_804F0064 *entry = FindMotionState(field_0x42C);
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

/* Chooses the motion pair and phase 1-3 by the value at 0x438 (below 1, below 2, then the rest)
 * and stores the value less the band's start at 0x448 (not limited in the last band). When the
 * phase changes from a positive one, it sets 0x430 to 0.0f, saves the current motion's position
 * as a fraction of its frame range (fn_800AA064), requests the new pair at once (fn_800AA3A4) and
 * applies the saved fraction to it (fn_800A9F9C), so the new pair continues from the same point. */
void MotionImpl::fn_802192D8() {
    float value = field_0x438;
    int first;
    int second;
    int phase;

    if (value < 1.0f) {
        field_0x448 = value;
        first = s_thresholdMotions[0][0];
        second = s_thresholdMotions[0][1];
        phase = 1;
        field_0x43C = 1.0f;
    } else if (value < 2.0f) {
        field_0x448 = value - 1.0f;
        first = s_thresholdMotions[1][0];
        second = s_thresholdMotions[1][1];
        phase = 2;
        field_0x43C = 1.0f;
    } else {
        field_0x448 = value - 2.0f;
        first = s_thresholdMotions[2][0];
        second = s_thresholdMotions[2][1];
        phase = 3;
        field_0x43C = 1.0f;
    }

    field_0x420[0] = first + (field_0x3E0 - 1);
    field_0x420[1] = second + (field_0x3E0 - 1);
    if (field_0x450 != phase) {
        if (field_0x450 > 0) {
            field_0x430 = 0.0f;
            float position = fn_800AA064();
            fn_800AA3A4();
            fn_800A9F9C(position);
        }
        field_0x450 = phase;
    }
}

/* UnkSlot13 and UnkSlot14 check the model, the hand task and the feather task but pass the
 * model's clump straight to fn_80038F94 or fn_80038FC0, whose traversal reads the clump's word at
 * 0x8 (USA 0x80456C70): a non-null model must hold a live clump. */
void MotionImpl::UnkSlot13() {
    if (field_0x60.Test(3)) {
        field_0x60.Reset(3);
        if (m_model != 0) {
            fn_80038F94(m_model->field_0x0);
        }
        if (m_hand != 0) {
            m_hand->fn_80070C64();
        }
        if (m_feather != 0) {
            m_feather->fn_8032D18C();
        }
    }
}

void MotionImpl::UnkSlot14() {
    if (!field_0x60.Test(3)) {
        field_0x60.Set(3);
        if (m_model != 0) {
            fn_80038FC0(m_model->field_0x0);
        }
        if (m_hand != 0) {
            m_hand->fn_80070C40();
        }
        if (m_feather != 0) {
            m_feather->fn_8032D15C();
        }
    }
}

/* Preconditions: m_npcOwner must be non-null and UnkResourceManager_800122D4::Instance() must
 * return a valid resource manager. The hand allocation is unchecked: the set-up call reads through
 * it. The feather allocation is stored as is; the other methods check it. The feather task caches
 * the matrix pointer of record 12 of the owner's registered motion (field_0x230, set by
 * PlayerMotion's constructor; this task unless another motion of the same owner was constructed
 * after it) and its updates dereference that pointer without a check while its model exists (see
 * BeeFeather.cpp). For this task, record 12 is node 1100 (s_nodeIds[12]): fn_801FD348 leaves its
 * matrix null when fn_80415E70 finds no transform and does not touch the records at all without
 * motion work. So the owner's registered motion must hold a live matrix in record 12 when the
 * feather task is created here, and that matrix must stay valid through the feather task's updates.
 * Setup invariant: whenever field_0x3E8 is created non-null, m_model must also be created non-null
 * before reaching fn_80219524 and UnkSlot3, because fn_80219524 sets bit 2 of field_0x60 solely on
 * field_0x3E8 != 0 and UnkSlot3 dereferences m_model unconditionally when bit 2 is set. */
void MotionImpl::fn_801ECD34() {
    UnkResourceManager_800122D4 *res = UnkResourceManager_800122D4::Instance();
    int key = fn_80078C4C(m_npcOwner.get());
    unsigned int motionId = res->GetPackId(key, 9);
    field_0x3E0 = res->GetMotionId(key, 11);
    field_0x3E8 = fn_8041B908(motionId, 2);
    m_model = NpcMotion::fn_801FD030(m_npcOwner, field_0x3E8, key, 2);
    fn_801FD348(s_nodeIds);
    m_hand = new NpcHand(this, m_npcOwner);
    m_hand->fn_80070C88(key, s_handIds, 2, fn_800AA584());
    m_feather = new Feather(this, m_npcOwner);
}

} // namespace Bee
} // namespace Npc
} // namespace Player

extern "C" Player::Npc::Bee::MotionImpl *
fn_80218FD0(Task *parent, const boost::shared_ptr<Player::Npc::Npc> &owner) {
    return new Player::Npc::Bee::MotionImpl(parent, owner);
}
