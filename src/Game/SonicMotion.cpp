/* Player::Npc::Sonic::MotionImpl (class name from RTTI): motion task for the Sonic NPC, with one
 * model and a hand task (two hand pairs). File name inferred from the class. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first).
 *
 * NonMatching: 31/35 functions (3,612/4,284 code bytes) match across all three regions; .ctors and
 * .sdata2 match, and the four .rodata tables are byte-identical (objdiff reports 36/1,044 data
 * bytes). Missing from the build: the four functions (672 bytes:
 * std::__vector_imp<void *, std::allocator<void *> >::insert at USA 0x8006CD9C and its helpers
 * std::copy at 0x8006CFD4, begin() at 0x8006D008, and std::copy_backward at 0x8006D010) and
 * insert's .rodata string "vector::insert length error\n" (USA 0x804AEBF0, 0x1D bytes), because
 * __vector_imp<T, Allocator>::insert is declared without a body in MSL <vector>. Added by the
 * build (all three regions):
 * - .text (0xFF4 vs 0x10BC; 41 vs 35 functions): 10 extra weak copies (UnkBitFlagWord<unsigned
 *   long>::Clear/Reset/Set/Test, Fn8040Vector3's copy constructor, boost::detail::shared_count's
 *   constructor and destructor, and boost::detail::sp_counted_base's destructor, destruct and
 *   release).
 * - .rodata (0x29B vs 0x260): two extra type-name strings,
 *   "SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo" (0x39 bytes first, shifting the
 *   four tables by +0x3C) and "boost::detail::sp_counted_base" (0x1F bytes last).
 * - .sdata (0x38 vs 0x28): two extra RTTI type records for CharaColliBaseCharInfo and
 *   boost::detail::sp_counted_base.
 * - .data (0x168 vs 0x168): bytes and relocation positions match through 0x150; 0x150..0x168 has
 *   sp_counted_base's weak vtable (three relocations) where the original has 0x18 zero bytes. */
#include "Game/NpcMotion.h"
/* Matching workaround: CharaColliBaseCharInfo.h is included for the CharaColliBase RTTI data that
 * its never-called stand-in function emits at the start of .rodata, .data and .sdata (0x804AE9B0,
 * 0x8051FAB0, 0x805E3E50 in USA (GUPE8P)), as in TVehicleCamera.cpp and KnucklesMotion.cpp;
 * without it those three are missing. The include also brings CharaColliBaseCharInfo's RTTI string
 * and type record along with the CharaColliBase data it is there for. This file does not use
 * CharaColliBase directly. Revisit when the original inline function behind that RTTI data is
 * found. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/NpcHand.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_80015A7C.h"
#include "Game/fn_80038E84.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/fn_804157E8_motion_control.h"

/* Matching workaround: fn_8006CD78 is declared extern "C" in Game/Player.h; defining it here
 * emits the original copy at USA 0x8006CD78 (behaviour from its body). Revisit if Game/Player.h
 * recovers the bitset class that owns it. */
extern "C" bool fn_8006CD78(const u32 *bits, int bit) {
    u32 idx = static_cast<u32>(bit);
    return (bits[idx >> 5] & (1u << (idx & 31))) != 0;
}

namespace Player {
namespace Npc {
namespace Sonic {

class MotionImpl : public NpcMotion {
  public:
    typedef void (MotionImpl::*StateFunction)();

    MotionImpl(Task *parent, const boost::shared_ptr<Npc> &owner) : NpcMotion(parent, owner) {
        m_state = 0;
        m_model = 0;
        m_hand = 0;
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

    void fn_8006C8F0(float dt);
    void fn_8006C894();
    void fn_8006C7B8();
    void fn_8006C658();
    void fn_8006C550();
    void fn_8006C49C();
    void fn_8006C3C0();

    /* 0x460 */ int m_state;
    /* 0x464 */ Unk80015A7C *m_model;
    /* 0x468 */ NpcHand *m_hand;
    /* 0x46C */ StateFunction m_preUpdateFn;
    /* 0x478 */ StateFunction m_postUpdateFn;
    /* 0x484: not used by this file (meaning unknown). */
    /* 0x484 */ u8 field_0x484[4];
};
CHECK_SIZEOF(MotionImpl, 0x488);

struct UnkStateFunctions_8051FAD4 {
    /* 0x00 */ MotionImpl::StateFunction field_0x0;
    /* 0x0C */ MotionImpl::StateFunction field_0xC;
};
CHECK_SIZEOF(UnkStateFunctions_8051FAD4, 0x18);

struct UnkMotionState_804AEA2C {
    /* 0x00 */ int field_0x0;
    /* 0x04 */ int field_0x4;
    /* 0x08 */ int field_0x8;
    /* 0x0C */ int field_0xC;
    /* 0x10 */ const UnkStateFunctions_8051FAD4 *field_0x10;
};
CHECK_SIZEOF(UnkMotionState_804AEA2C, 0x14);

static UnkStateFunctions_8051FAD4 s_stateFunctions = {&MotionImpl::fn_8006C894,
                                                      &MotionImpl::fn_8006C7B8};
static UnkStateFunctions_8051FAD4 s_thresholdFunctions = {&MotionImpl::fn_8006C658, 0};
static UnkStateFunctions_8051FAD4 s_state7Functions = {&MotionImpl::fn_8006C550, 0};
static UnkStateFunctions_8051FAD4 s_state12Functions = {0, &MotionImpl::fn_8006C49C};
static UnkStateFunctions_8051FAD4 s_state41Functions = {0, &MotionImpl::fn_8006C3C0};

/* The two pairs of ids that the hand task looks up with the NPC's resource key (meaning
 * unknown). */
static const int s_handIds[2][2] = {{3, 5}, {4, 6}};

static const int s_nodeIds[14] = {
    -1, -2, 30, 24, 24, 28, 28, 44, 43, 48, 47, 40, -1, -1,
};

static const UnkMotionState_804AEA2C s_motionStates[17] = {
    {0, 17, -1, 0, &s_stateFunctions},
    {1, -1, -1, 0, &s_thresholdFunctions},
    {9, 3, 4, 1, &s_stateFunctions},
    {5, 19, -1, 1, &s_stateFunctions},
    {6, 13, -1, 0, &s_stateFunctions},
    {7, -1, -1, 0, &s_state7Functions},
    {12, 20, -1, 0, &s_state12Functions},
    {3, 23, -1, 0, &s_stateFunctions},
    {4, 24, -1, 0, &s_stateFunctions},
    {38, 13, -1, 0, &s_stateFunctions},
    {11, 11, -1, 1, &s_stateFunctions},
    {41, 8, -1, 0, &s_state41Functions},
    {29, 25, -1, 0, &s_stateFunctions},
    {30, 1, -1, 0, &s_stateFunctions},
    {8, 2, -1, 0, &s_stateFunctions},
    {46, 26, -1, 0, &s_stateFunctions},
    {48, 0, 0, 0, 0},
};

/* The motion pairs that fn_8006C658 chooses by the value at 0x438: below 1, below 2, below 3 and
 * the rest (meaning unknown). */
static const int s_thresholdMotions[4][2] = {{17, 35}, {35, 30}, {30, 27}, {27, 31}};

static inline const UnkMotionState_804AEA2C *FindMotionState(int state) {
    const UnkMotionState_804AEA2C *entry = s_motionStates;
    while (entry->field_0x0 < 48) {
        if (entry->field_0x0 == state) {
            return entry;
        }
        entry++;
    }
    return &s_motionStates[0];
}

/* The hand task is created with this task as its parent; this destructor does not delete it, and
 * Task::~Task only unlinks this task from its own parent. */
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
        fn_8006C8F0(dt);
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

    const UnkMotionState_804AEA2C *entry = FindMotionState(field_0x42C);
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

/* Precondition: whenever bit 2 of field_0x60 is set (by fn_8006C8F0), m_model must be non-null. */
void MotionImpl::UnkSlot3(std::vector<void *> &objects) {
    if (field_0x60.Test(2)) {
        void *clump = m_model->field_0x0;
        objects.push_back(clump);
        if (m_hand != 0) {
            m_hand->fn_80070CD0(objects);
        }
    }
}

/* Preconditions: m_npcOwner must be non-null; on the active motion-work path (field_0x3E8 != 0),
 * m_npcOwner's state pointer at 0x290 must be non-null because fn_80073908 reads its float at 0x8
 * without a null check; and when fn_80073A20() remains false at the end of the update,
 * m_npcOwner->field_0x278 must be non-null because fn_803563D0 reads its byte at 0x24 immediately. */
void MotionImpl::fn_8006C8F0(float dt) {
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

void MotionImpl::fn_8006C894() {
    switch (field_0x450) {
    case 0:
        if (field_0x440[0] == field_0x420[0]) {
            fn_800A9F9C(0.0f);
        }
        field_0x450++;
        break;
    }
}

void MotionImpl::fn_8006C7B8() {
    switch (field_0x450) {
    case 1: {
        const UnkMotionState_804AEA2C *entry = FindMotionState(field_0x42C);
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
void MotionImpl::fn_8006C658() {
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

/* Precondition: m_owner must be non-null. In phase 0, projects m_owner->field_0x18 onto
 * m_owner->field_0xF4, normalises the perpendicular component, and selects motion 21, 29 or 28
 * (relative to field_0x3E0) from fn_80093C60. In phase 1, once fn_800A9E1C(m_owner) returns true,
 * switches to motion 23 with blend time 10.0f. */
void MotionImpl::fn_8006C550() {
    switch (field_0x450) {
    case 0: {
        Fn8040Vector3 dir;
        fn_8040F990(0, &dir, m_owner->field_0x18, m_owner->field_0xF4);
        fn_8040CE74(&dir);
        switch (fn_80093C60(m_owner, &dir)) {
        case 0:
        case 3:
            field_0x420[0] = 21 + (field_0x3E0 - 1);
            break;
        case 1:
            field_0x420[0] = 29 + (field_0x3E0 - 1);
            break;
        case 2:
            field_0x420[0] = 28 + (field_0x3E0 - 1);
            break;
        }
        field_0x420[1] = -1;
        field_0x450++;
        break;
    }
    case 1:
        if (fn_800A9E1C(m_owner)) {
            field_0x420[0] = 23 + (field_0x3E0 - 1);
            field_0x430 = 10.0f;
            field_0x450++;
        }
        break;
    }
}

/* Precondition: m_npcOwner must be non-null once the first motion has reached its target. When
 * the motion at 0x440 equals the one requested at 0x420 and fn_800A9E1C returns true, clears
 * bit 3 of the owner's flags at 0xB4, requests motion 22 alone (relative to the base at 0x3E0)
 * and sets 0x430 to 0.0f and 0x43C to 1.0f. */
void MotionImpl::fn_8006C49C() {
    switch (field_0x450) {
    case 0:
        if (field_0x440[0] == field_0x420[0]) {
            if (fn_800A9E1C(m_npcOwner)) {
                m_npcOwner->field_0xB4.Reset(3);
                field_0x420[0] = 22 + (field_0x3E0 - 1);
                field_0x420[1] = -1;
                field_0x430 = 0.0f;
                field_0x43C = 1.0f;
                field_0x450++;
            }
        }
        break;
    }
}

/* Precondition: m_npcOwner must be non-null. Requests motion 9 (relative to the base at 0x3E0)
 * once fn_800A9E1C returns true, then motion 10 once bit 2 of the owner's flag set at 0xA8 is set;
 * both steps clear bit 3 of the owner's flags at 0xB4. */
void MotionImpl::fn_8006C3C0() {
    switch (field_0x450) {
    case 0:
        if (fn_800A9E1C(m_npcOwner)) {
            m_npcOwner->field_0xB4.Reset(3);
            field_0x420[0] = 9 + (field_0x3E0 - 1);
            field_0x450++;
        }
        break;
    case 1:
        m_npcOwner->field_0xB4.Reset(3);
        if (fn_8006CD78(m_npcOwner->field_0xA8.field_0x0, 2)) {
            field_0x420[0] = 10 + (field_0x3E0 - 1);
            field_0x450++;
        }
        break;
    }
}

/* UnkSlot13 and UnkSlot14 check the model and the hand task but pass the model's clump straight to
 * fn_80038F94 or fn_80038FC0, whose traversal reads the clump's word at 0x8 (USA 0x80456C70): a
 * non-null model must hold a live clump. */
void MotionImpl::UnkSlot13() {
    if (field_0x60.Test(3)) {
        field_0x60.Reset(3);
        if (m_model != 0) {
            fn_80038F94(m_model->field_0x0);
        }
        if (m_hand != 0) {
            m_hand->fn_80070C64();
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
    }
}

/* Preconditions: m_npcOwner must be non-null and UnkResourceManager_800122D4::Instance() must
 * return a valid resource manager. The hand allocation is unchecked: the set-up call reads through
 * it. Setup invariant: whenever field_0x3E8 is created non-null, m_model must also be created
 * non-null before reaching fn_8006C8F0 and UnkSlot3, because fn_8006C8F0 sets bit 2 of field_0x60
 * solely on field_0x3E8 != 0 and UnkSlot3 dereferences m_model unconditionally when bit 2 is set.
 */
void MotionImpl::fn_801ECD34() {
    UnkResourceManager_800122D4 *res = UnkResourceManager_800122D4::Instance();
    int key = fn_80078C4C(m_npcOwner.get());
    unsigned int motionId = res->GetPackId(key, 8);
    field_0x3E0 = res->GetMotionId(key, 9);
    field_0x3E8 = fn_8041B908(motionId, 2);
    m_model = NpcMotion::fn_801FD030(m_npcOwner, field_0x3E8, key, 2);
    m_hand = new NpcHand(this, m_npcOwner);
    m_hand->fn_80070C88(key, s_handIds, 2, fn_800AA584());
    fn_801FD348(s_nodeIds);
}

} // namespace Sonic
} // namespace Npc
} // namespace Player

extern "C" Player::Npc::NpcMotion *fn_8006C0B0(Task *parent,
                                               const boost::shared_ptr<Player::Npc::Npc> &owner) {
    return new Player::Npc::Sonic::MotionImpl(parent, owner);
}
