/* Player::Npc::Rouge::MotionImpl (class name from RTTI): motion task for the Rouge NPC, with one
 * model. File name inferred from the class. It is Game/OmegaMotion.cpp's code (Espio's without the
 * hand task: model at 0x464, state function pointers at 0x468 and 0x474), but its motion-state
 * entries keep the word at 0xC that the hand-task files pass to the hand.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/RougeMotion.h"

#include "Game/NpcMotion.h"
/* Matching workaround: CharaColliBaseCharInfo.h is included for the CharaColliBase RTTI data that
 * its never-called stand-in function emits at the start of .rodata, .data and .sdata (0x804EFCC0,
 * 0x80545340, 0x805E9748 in USA (GUPE8P)), as in TVehicleCamera.cpp; without it those three are
 * missing. This file does not use CharaColliBase directly. Revisit when the original inline
 * function behind that RTTI data is found. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_80015A7C.h"
#include "Game/fn_80038E84.h"
#include "Game/fn_804157E8_motion_control.h"

namespace Player {
namespace Npc {
namespace Rouge {

class MotionImpl : public NpcMotion {
  public:
    typedef void (MotionImpl::*StateFunction)();

    MotionImpl(Task *parent, const boost::shared_ptr<Npc> &owner) : NpcMotion(parent, owner) {
        m_state = 0;
        m_model = 0;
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

    void fn_80218348(float dt);
    void fn_802182EC();
    void fn_80218210();
    void fn_802180B0();
    void fn_80217FFC();
    void fn_80217F20();

    /* 0x460 */ int m_state;
    /* 0x464 */ Unk80015A7C *m_model;
    /* 0x468 */ StateFunction m_preUpdateFn;
    /* 0x474 */ StateFunction m_postUpdateFn;
};
CHECK_SIZEOF(MotionImpl, 0x480);

struct UnkStateFunctions_80545364 {
    /* 0x00 */ MotionImpl::StateFunction field_0x0;
    /* 0x0C */ MotionImpl::StateFunction field_0xC;
};
CHECK_SIZEOF(UnkStateFunctions_80545364, 0x18);

struct UnkMotionState_804EFD2C {
    /* 0x00 */ int field_0x0;
    /* 0x04 */ int field_0x4;
    /* 0x08 */ int field_0x8;
    /* 0x0C: read by no code in this file; the hand-task motion files pass the same word to their
     * hand task (meaning unknown). */
    /* 0x0C */ int field_0xC;
    /* 0x10 */ const UnkStateFunctions_80545364 *field_0x10;
};
CHECK_SIZEOF(UnkMotionState_804EFD2C, 0x14);

static UnkStateFunctions_80545364 s_stateFunctions = {&MotionImpl::fn_802182EC,
                                                      &MotionImpl::fn_80218210};
static UnkStateFunctions_80545364 s_thresholdFunctions = {&MotionImpl::fn_802180B0, 0};
static UnkStateFunctions_80545364 s_state12Functions = {0, &MotionImpl::fn_80217FFC};
static UnkStateFunctions_80545364 s_state41Functions = {0, &MotionImpl::fn_80217F20};

static const int s_nodeIds[14] = {
    -1, -2, 30, 24, 24, 28, 28, 44, 43, 48, 47, 40, -1, -1,
};

static const UnkMotionState_804EFD2C s_motionStates[14] = {
    {0, 12, -1, 0, &s_stateFunctions},   {1, -1, -1, 0, &s_thresholdFunctions},
    {9, 2, 3, 0, &s_stateFunctions},     {5, 14, -1, 0, &s_stateFunctions},
    {6, 11, -1, 0, &s_stateFunctions},   {12, 15, -1, 0, &s_state12Functions},
    {3, 17, -1, 0, &s_stateFunctions},   {4, 18, -1, 0, &s_stateFunctions},
    {38, 11, -1, 1, &s_stateFunctions},  {11, 10, -1, 1, &s_stateFunctions},
    {41, 7, -1, 1, &s_state41Functions}, {30, 1, -1, 0, &s_stateFunctions},
    {46, 19, -1, 1, &s_stateFunctions},  {48, 0, 0, 0, 0},
};

/* The motion pairs that fn_802180B0 chooses by the value at 0x438: below 1, below 2, below 3 and
 * the rest (meaning unknown). */
static const int s_thresholdMotions[4][2] = {{12, 24}, {24, 21}, {21, 20}, {20, 22}};

static inline const UnkMotionState_804EFD2C *FindMotionState(int state) {
    const UnkMotionState_804EFD2C *entry = s_motionStates;
    while (entry->field_0x0 < 48) {
        if (entry->field_0x0 == state) {
            return entry;
        }
        entry++;
    }
    return &s_motionStates[0];
}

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
        fn_80218348(dt);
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

    const UnkMotionState_804EFD2C *entry = FindMotionState(field_0x42C);
    if (entry->field_0x4 >= 0) {
        field_0x420[0] = entry->field_0x4 + (field_0x3E0 - 1);
        field_0x420[1] = -1;
    }

    m_preUpdateFn = entry->field_0x10->field_0x0;
    m_postUpdateFn = entry->field_0x10->field_0xC;
    field_0x450 = 0;
    m_npcOwner->field_0xB4.Clear();
}

/* Precondition: whenever bit 2 of field_0x60 is set (by fn_80218348), m_model must be non-null. */
void MotionImpl::UnkSlot3(std::vector<void *> &objects) {
    if (field_0x60.Test(2)) {
        void *clump = m_model->field_0x0;
        objects.push_back(clump);
    }
}

/* Preconditions: m_npcOwner must be non-null; on the active motion-work path (field_0x3E8 != 0),
 * m_npcOwner's state pointer at 0x290 must be non-null because fn_80073908 reads its float at 0x8
 * without a null check; and when fn_80073A20() remains false at the end of the update,
 * m_npcOwner->field_0x278 must be non-null because fn_803563D0 reads its byte at 0x24 immediately. */
void MotionImpl::fn_80218348(float dt) {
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

        fn_800A9EA0();
        fn_801FD130(vec);
        if (m_postUpdateFn != 0) {
            (this->*m_postUpdateFn)();
        }
    }

    fn_80079860(m_npcOwner.get());
    if (!m_npcOwner->fn_80073A20()) {
        fn_803563D0(m_npcOwner->field_0x278, 4.0f);
    }
}

void MotionImpl::fn_802182EC() {
    switch (field_0x450) {
    case 0:
        if (field_0x440[0] == field_0x420[0]) {
            fn_800A9F9C(0.0f);
        }
        field_0x450++;
        break;
    }
}

void MotionImpl::fn_80218210() {
    switch (field_0x450) {
    case 1: {
        const UnkMotionState_804EFD2C *entry = FindMotionState(field_0x42C);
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

/* Chooses the motion pair and phase 1-4 by the value at 0x438 (below 1, 2 and 3, then the rest)
 * and stores the value less the band's start at 0x448 (at most 1.0f in the last band). When the
 * phase changes from a positive one, it sets 0x430 to 0.0f, saves the current motion's position
 * as a fraction of its frame range (fn_800AA064), requests the new pair at once (fn_800AA3A4) and
 * applies the saved fraction to it (fn_800A9F9C), so the new pair continues from the same point. */
void MotionImpl::fn_802180B0() {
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
    } else if (value < 3.0f) {
        field_0x448 = value - 2.0f;
        first = s_thresholdMotions[2][0];
        second = s_thresholdMotions[2][1];
        phase = 3;
        field_0x43C = 1.0f;
    } else {
        field_0x448 = value - 3.0f;
        first = s_thresholdMotions[3][0];
        second = s_thresholdMotions[3][1];
        field_0x448 = field_0x448 < 1.0f ? field_0x448 : 1.0f;
        phase = 4;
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

/* Precondition: m_npcOwner must be non-null once the first motion has reached its target. When
 * the motion at 0x440 equals the one requested at 0x420 and fn_800A9E1C returns true, clears
 * bit 3 of the owner's flags at 0xB4, requests motion 16 alone (relative to the base at 0x3E0)
 * and sets 0x430 to 0.0f and 0x43C to 1.0f. */
void MotionImpl::fn_80217FFC() {
    switch (field_0x450) {
    case 0:
        if (field_0x440[0] == field_0x420[0]) {
            if (fn_800A9E1C(m_npcOwner)) {
                m_npcOwner->field_0xB4.Reset(3);
                field_0x420[0] = 16 + (field_0x3E0 - 1);
                field_0x420[1] = -1;
                field_0x430 = 0.0f;
                field_0x43C = 1.0f;
                field_0x450++;
            }
        }
        break;
    }
}

/* Precondition: m_npcOwner must be non-null. Requests motion 8 (relative to the base at 0x3E0)
 * once fn_800A9E1C returns true, then motion 9 once bit 2 of the owner's flag set at 0xA8 is set;
 * both steps clear bit 3 of the owner's flags at 0xB4. */
void MotionImpl::fn_80217F20() {
    switch (field_0x450) {
    case 0:
        if (fn_800A9E1C(m_npcOwner)) {
            m_npcOwner->field_0xB4.Reset(3);
            field_0x420[0] = 8 + (field_0x3E0 - 1);
            field_0x450++;
        }
        break;
    case 1:
        m_npcOwner->field_0xB4.Reset(3);
        if (fn_8006CD78(m_npcOwner->field_0xA8.field_0x0, 2)) {
            field_0x420[0] = 9 + (field_0x3E0 - 1);
            field_0x450++;
        }
        break;
    }
}

/* UnkSlot13 and UnkSlot14 check the model but pass the model's clump straight to
 * fn_80038F94 or fn_80038FC0, whose traversal reads the clump's word at 0x8 (USA 0x80456C70): a
 * non-null model must hold a live clump. */
void MotionImpl::UnkSlot13() {
    if (field_0x60.Test(3)) {
        field_0x60.Reset(3);
        if (m_model != 0) {
            fn_80038F94(m_model->field_0x0);
        }
    }
}

void MotionImpl::UnkSlot14() {
    if (!field_0x60.Test(3)) {
        field_0x60.Set(3);
        if (m_model != 0) {
            fn_80038FC0(m_model->field_0x0);
        }
    }
}

/* Preconditions: m_npcOwner must be non-null and UnkResourceManager_800122D4::Instance() must
 * return a valid resource manager. Setup invariant: whenever field_0x3E8 is created non-null,
 * m_model must also be created non-null before reaching fn_80218348 and UnkSlot3, because
 * fn_80218348 sets bit 2 of field_0x60 solely on field_0x3E8 != 0 and UnkSlot3 dereferences m_model
 * unconditionally when bit 2 is set. */
void MotionImpl::fn_801ECD34() {
    UnkResourceManager_800122D4 *res = UnkResourceManager_800122D4::Instance();
    int key = fn_80078C4C(m_npcOwner.get());
    unsigned int motionId = res->GetPackId(key, 4);
    field_0x3E0 = res->GetMotionId(key, 5);
    field_0x3E8 = fn_8041B908(motionId, 2);
    m_model = NpcMotion::fn_801FD030(m_npcOwner, field_0x3E8, key, 2);
    fn_801FD348(s_nodeIds);
}

} // namespace Rouge
} // namespace Npc
} // namespace Player

extern "C" Player::Npc::Rouge::MotionImpl *
fn_80217CCC(Task *parent, const boost::shared_ptr<Player::Npc::Npc> &owner) {
    return new Player::Npc::Rouge::MotionImpl(parent, owner);
}
