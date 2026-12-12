/* Player::Npc::Tails::MotionImpl (class name from RTTI): motion task for the Tails NPC, with one
 * model, a hand task and a tail task (Game/TailsTail.cpp). File name inferred from the class. It
 * follows Game/EspioMotion.cpp with the tail task added at 0x46C: the state function pointers move
 * to 0x470 and 0x47C, the motion-state entries carry a word for the tail task, and the loader
 * repeats NpcMotion::fn_801FD348's node lookup inline instead of calling it.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/TailsMotion.h"

#include "Game/NpcMotion.h"
/* Matching workaround: CharaColliBaseCharInfo.h is included for the CharaColliBase RTTI data that
 * its never-called stand-in function emits at the start of .rodata, .data and .sdata (0x804EEF88,
 * 0x80544AC0, 0x805E95A8 in USA (GUPE8P)), as in TVehicleCamera.cpp; without it those three are
 * missing. This file does not use CharaColliBase directly. Revisit when the original inline
 * function behind that RTTI data is found. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/NpcHand.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/TailsTail.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_80015A7C.h"
#include "Game/fn_80038E84.h"
#include "Game/fn_804157E8_motion_control.h"

namespace Player {
namespace Npc {
namespace Tails {

class MotionImpl : public NpcMotion {
  public:
    typedef void (MotionImpl::*StateFunction)();

    MotionImpl(Task *parent, const boost::shared_ptr<Npc> &owner) : NpcMotion(parent, owner) {
        m_state = 0;
        m_model = 0;
        m_hand = 0;
        m_tail = 0;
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

    void fn_802135CC(float dt);
    void fn_80213570();
    void fn_80213494();
    void fn_80213328();
    void fn_80213274();
    void fn_80213198();
    /* 0x460 */ int m_state;
    /* 0x464 */ Unk80015A7C *m_model;
    /* 0x468 */ NpcHand *m_hand;
    /* 0x46C */ Tail *m_tail;
    /* 0x470 */ StateFunction m_preUpdateFn;
    /* 0x47C */ StateFunction m_postUpdateFn;
};
CHECK_SIZEOF(MotionImpl, 0x488);

struct UnkStateFunctions_80544AE4 {
    /* 0x00 */ MotionImpl::StateFunction field_0x0;
    /* 0x0C */ MotionImpl::StateFunction field_0xC;
};
CHECK_SIZEOF(UnkStateFunctions_80544AE4, 0x18);

struct UnkMotionState_804EF004 {
    /* 0x00 */ int field_0x0;
    /* 0x04 */ int field_0x4;
    /* 0x08 */ int field_0x8;
    /* 0x0C */ int field_0xC;
    /* 0x10: passed to the tail task's fn_8032CD90 (meaning unknown). */
    /* 0x10 */ int field_0x10;
    /* 0x14 */ const UnkStateFunctions_80544AE4 *field_0x14;
};
CHECK_SIZEOF(UnkMotionState_804EF004, 0x18);

static UnkStateFunctions_80544AE4 s_stateFunctions = {&MotionImpl::fn_80213570,
                                                      &MotionImpl::fn_80213494};
static UnkStateFunctions_80544AE4 s_thresholdFunctions = {&MotionImpl::fn_80213328, 0};
static UnkStateFunctions_80544AE4 s_state12Functions = {0, &MotionImpl::fn_80213274};
static UnkStateFunctions_80544AE4 s_state41Functions = {0, &MotionImpl::fn_80213198};

/* Pairs of ids that the hand task looks up with the NPC's resource key (meaning unknown). */
static const int s_handIds[2][2] = {{4, 6}, {5, 7}};

static const int s_nodeIds[14] = {
    -1, -2, 30, 24, 24, 28, 28, 44, 43, 48, 47, 40, 400, -1,
};

static const UnkMotionState_804EF004 s_motionStates[14] = {
    {0, 10, -1, 0, 0, &s_stateFunctions},   {1, -1, -1, 0, 16, &s_thresholdFunctions},
    {9, 2, 3, 0, 2, &s_stateFunctions},     {5, 12, -1, 1, 10, &s_stateFunctions},
    {6, 9, -1, 0, 9, &s_stateFunctions},    {12, 13, -1, 0, 11, &s_state12Functions},
    {3, 15, -1, 0, 13, &s_stateFunctions},  {4, 16, -1, 0, 14, &s_stateFunctions},
    {38, 9, -1, 1, 9, &s_stateFunctions},   {11, 8, -1, 1, 8, &s_stateFunctions},
    {41, 5, -1, 1, 5, &s_state41Functions}, {30, 1, -1, 0, 1, &s_stateFunctions},
    {46, 17, -1, 0, 15, &s_stateFunctions}, {48, 0, 0, 0, 0, 0},
};

/* The motion pairs that fn_80213328 chooses by the value at 0x438: below 1, below 2, below 3 and
 * the rest, and the word it passes to the tail task for each (meanings unknown). */
static const int s_thresholdMotions[4][2] = {{10, 22}, {22, 19}, {19, 18}, {18, 20}};
static const int s_thresholdTailArgs[4] = {16, 17, 18, 19};

static inline const UnkMotionState_804EF004 *FindMotionState(int state) {
    const UnkMotionState_804EF004 *entry = s_motionStates;
    while (entry->field_0x0 < 48) {
        if (entry->field_0x0 == state) {
            return entry;
        }
        entry++;
    }
    return &s_motionStates[0];
}

/* The hand and tail tasks are created with this task as their parent; this destructor does not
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
        fn_802135CC(dt);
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

    const UnkMotionState_804EF004 *entry = FindMotionState(field_0x42C);
    if (entry->field_0x4 >= 0) {
        field_0x420[0] = entry->field_0x4 + (field_0x3E0 - 1);
        field_0x420[1] = -1;
    }

    m_preUpdateFn = entry->field_0x14->field_0x0;
    m_postUpdateFn = entry->field_0x14->field_0xC;
    field_0x450 = 0;
    m_npcOwner->field_0xB4.Clear();
    if (m_hand != 0) {
        m_hand->fn_80070CAC(entry->field_0xC);
    }
    if (m_tail != 0) {
        m_tail->fn_8032CD90(entry->field_0x10);
    }
}

/* Precondition: whenever bit 2 of field_0x60 is set (by fn_802135CC), m_model must be non-null. */
void MotionImpl::UnkSlot3(std::vector<void *> &objects) {
    if (field_0x60.Test(2)) {
        void *clump = m_model->field_0x0;
        objects.push_back(clump);
        if (m_hand != 0) {
            m_hand->fn_80070CD0(objects);
        }
        if (m_tail != 0) {
            m_tail->fn_8032CDD8(objects);
        }
    }
}

/* Preconditions: m_npcOwner must be non-null; on the active motion-work path (field_0x3E8 != 0),
 * m_npcOwner's state pointer at 0x290 must be non-null because fn_80073908 reads its float at 0x8
 * without a null check; and when fn_80073A20() remains false at the end of the update,
 * m_npcOwner->field_0x278 must be non-null because fn_803563D0 reads its byte at 0x24 immediately. */
void MotionImpl::fn_802135CC(float dt) {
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

void MotionImpl::fn_80213570() {
    switch (field_0x450) {
    case 0:
        if (field_0x440[0] == field_0x420[0]) {
            fn_800A9F9C(0.0f);
        }
        field_0x450++;
        break;
    }
}

void MotionImpl::fn_80213494() {
    switch (field_0x450) {
    case 1: {
        const UnkMotionState_804EF004 *entry = FindMotionState(field_0x42C);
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
 * applies the saved fraction to it (fn_800A9F9C), so the new pair continues from the same point.
 * After any phase change it passes the new phase's word to the tail task's fn_8032CD90 without
 * checking the tail task (USA (GUPE8P) 0x80213468-0x80213474), so the tail task must have been
 * created. */
void MotionImpl::fn_80213328() {
    float value = field_0x438;
    int first;
    int second;
    int phase;

    if (value < 1.0f) {
        field_0x448 = value;
        phase = 1;
        field_0x43C = 1.0f;
    } else if (value < 2.0f) {
        field_0x448 = value - 1.0f;
        phase = 2;
        field_0x43C = 1.0f;
    } else if (value < 3.0f) {
        field_0x448 = value - 2.0f;
        phase = 3;
        field_0x43C = 1.0f;
    } else {
        field_0x448 = value - 3.0f;
        field_0x448 = field_0x448 < 1.0f ? field_0x448 : 1.0f;
        phase = 4;
        field_0x43C = 1.0f;
    }

    /* phase is always 1-4 here, so first and second are always read from the table. The original
     * still tests phase before reading them and stores the pair unconditionally (USA (GUPE8P)
     * 0x802133D4-0x802133F0); with phase <= 0 the stored values would be indeterminate, but no
     * path reaches that. */
    if (phase > 0) {
        first = s_thresholdMotions[phase - 1][0];
        second = s_thresholdMotions[phase - 1][1];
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
        if (field_0x450 > 0) {
            m_tail->fn_8032CD90(s_thresholdTailArgs[field_0x450 - 1]);
        }
    }
}

/* Precondition: m_npcOwner must be non-null once the first motion has reached its target. When
 * the motion at 0x440 equals the one requested at 0x420 and fn_800A9E1C returns true, clears
 * bit 3 of the owner's flags at 0xB4, requests motion 14 alone (relative to the base at 0x3E0)
 * and sets 0x430 to 0.0f and 0x43C to 1.0f. */
void MotionImpl::fn_80213274() {
    switch (field_0x450) {
    case 0:
        if (field_0x440[0] == field_0x420[0]) {
            if (fn_800A9E1C(m_npcOwner)) {
                m_npcOwner->field_0xB4.Reset(3);
                field_0x420[0] = 14 + (field_0x3E0 - 1);
                field_0x420[1] = -1;
                field_0x430 = 0.0f;
                field_0x43C = 1.0f;
                field_0x450++;
            }
        }
        break;
    }
}

/* Precondition: m_npcOwner must be non-null. Requests motion 6 (relative to the base at 0x3E0)
 * once fn_800A9E1C returns true, then motion 7 once bit 2 of the owner's flag set at 0xA8 is set;
 * both steps clear bit 3 of the owner's flags at 0xB4. */
void MotionImpl::fn_80213198() {
    switch (field_0x450) {
    case 0:
        if (fn_800A9E1C(m_npcOwner)) {
            m_npcOwner->field_0xB4.Reset(3);
            field_0x420[0] = 6 + (field_0x3E0 - 1);
            field_0x450++;
        }
        break;
    case 1:
        m_npcOwner->field_0xB4.Reset(3);
        if (fn_8006CD78(m_npcOwner->field_0xA8.field_0x0, 2)) {
            field_0x420[0] = 7 + (field_0x3E0 - 1);
            field_0x450++;
        }
        break;
    }
}

/* UnkSlot13 and UnkSlot14 check the model, the hand task and the tail task but pass the model's
 * clump straight to fn_80038F94 or fn_80038FC0, whose traversal reads the clump's word at 0x8 (USA
 * 0x80456C70): a non-null model must hold a live clump. */
void MotionImpl::UnkSlot13() {
    if (field_0x60.Test(3)) {
        field_0x60.Reset(3);
        if (m_model != 0) {
            fn_80038F94(m_model->field_0x0);
        }
        if (m_hand != 0) {
            m_hand->fn_80070C64();
        }
        if (m_tail != 0) {
            m_tail->fn_8032CD60();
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
        if (m_tail != 0) {
            m_tail->fn_8032CD30();
        }
    }
}

/* Preconditions: m_npcOwner must be non-null and UnkResourceManager_800122D4::Instance() must
 * return a valid resource manager. The hand allocation is unchecked: the set-up call reads through
 * it. The tail task's constructor caches the matrix pointer of record 12 of the owner's registered
 * motion (field_0x230, set by PlayerMotion's constructor; this task unless another motion of the
 * same owner was constructed after it) and its updates dereference that pointer without a check
 * while its model exists (see TailsTail.cpp). For this task, record 12 is node 400 (s_nodeIds[12]):
 * the loop below leaves its matrix null when fn_80415E70 finds no transform and does not touch the
 * records at all without motion work. So the owner's registered motion must hold a live matrix in
 * record 12 when the tail task is created here, and that matrix must stay valid through the tail
 * task's updates. fn_80213328 later calls the tail task without a check. Setup invariant: whenever
 * field_0x3E8 is created non-null, m_model must also be created non-null before reaching
 * fn_802135CC and UnkSlot3, because fn_802135CC sets bit 2 of field_0x60 solely on field_0x3E8 != 0
 * and UnkSlot3 dereferences m_model unconditionally when bit 2 is set. */
void MotionImpl::fn_801ECD34() {
    UnkResourceManager_800122D4 *res = UnkResourceManager_800122D4::Instance();
    int key = fn_80078C4C(m_npcOwner.get());
    unsigned int motionId = res->GetPackId(key, 9);
    field_0x3E0 = res->GetMotionId(key, 11);
    field_0x3E8 = fn_8041B908(motionId, 2);
    m_model = NpcMotion::fn_801FD030(m_npcOwner, field_0x3E8, key, 2);
    /* The same node lookup as NpcMotion::fn_801FD348, which the other NPC motion loaders call;
     * in this loader the original expands it in place. Residual (NonMatching): the original
     * copies the loop counter's zero into the table offset (USA (GUPE8P) 0x80212F58-0x80212F60,
     * mr r28,r25), so its registers differ from this form's: in the loop (r25/r26 exchanged),
     * and r25 where this form uses r27 for the resource manager and the motion id before the
     * loop and for the new tail task after it. Both loaders are 0x1B0 bytes; compared word
     * by word at equal offsets, with relocated fields masked, 18 of the 108 words differ in each
     * region (+0x20 to +0x5C, +0xA8 to +0x118 and +0x170 to +0x198), and the two s_nodeIds
     * relocations move from +0xA8/+0xB0 to +0xAC/+0xB8. The other 15 functions match. Revisit
     * when the remaining motion loaders are decompiled or another expansion of this loop is
     * found. */
    if (field_0x3E8 != 0) {
        for (int i = 0; i < 14; i++) {
            int id = s_nodeIds[i];
            bool owned = true;
            Fn8040Matrix34 *matrix;
            switch (id) {
            case -1:
                matrix = &field_0x70;
                break;
            case -2:
                matrix = &field_0xA0;
                break;
            default: {
                MotionTransform *transform = fn_80415E70(field_0x3E8, id);
                if (transform == 0) {
                    owned = false;
                }
                /* As in fn_801FD348: matrix is MotionTransform's first member. */
                matrix = reinterpret_cast<Fn8040Matrix34 *>(transform);
                break;
            }
            }
            field_0xD0[i].field_0x0 = matrix;
            field_0xD0[i].field_0x34 = owned;
        }
    }
    m_hand = new NpcHand(this, m_npcOwner);
    m_hand->fn_80070C88(key, s_handIds, 2, fn_800AA584());
    m_tail = new Tail(this, m_npcOwner, fn_800AA584());
}

} // namespace Tails
} // namespace Npc
} // namespace Player

extern "C" Player::Npc::Tails::MotionImpl *
fn_80212E0C(Task *parent, const boost::shared_ptr<Player::Npc::Npc> &owner) {
    return new Player::Npc::Tails::MotionImpl(parent, owner);
}
