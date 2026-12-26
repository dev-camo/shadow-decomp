/* Player::Npc::Sonic::MotionImpl (class name from RTTI): motion task for the Sonic NPC, with one
 * model and a hand task (two hand pairs). File name inferred from the class. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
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
#include "Game/PlayerCalc.h"
/* Matching workaround: nothing in this file uses the player manager. The first copy of its instance
 * pointer (USA (GUPE8P) 0x805EE2E8) and that of the default parameters (0x805EE2F0, see
 * Game/NpcControlNoControl.cpp) stand between the .sbss of Game/WeaponStickBase.cpp and that of
 * Game/NpcControlRestartFollow.cpp (0x805EE2F8). Seven files without other .sbss are linked there.
 * The .sbss of a file starts at a multiple of 8, so the pointers come from two of the seven, which
 * include the classes (see Game/Singleton.h). That this file has the first pointer is inferred: it
 * is the first of the NPC files, and Game/Npc.cpp uses the manager. Revisit if something shows
 * which file it is. */
#include "Game/PlayerManager.h"
#include "Game/ResourceManager.h"
#include "Game/MotionBinding.h"
#include "Game/ClumpUtility.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/MotionControl.h"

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
    virtual void Setup();

    /* Private state and update helpers (names inferred). */
    void UpdateMotion(float dt);
    void PreUpdateDefault();
    void PostUpdateDefault();
    void PreUpdateSpeedBlend();
    void PreUpdateDirectionalJump();
    void PostUpdateSpin();
    void PostUpdateDamage();

    /* 0x460 */ int m_state;
    /* 0x464 */ MotionBinding *m_model;
    /* 0x468 */ NpcHand *m_hand;
    /* 0x46C */ StateFunction m_preUpdateFn;
    /* 0x478 */ StateFunction m_postUpdateFn;
    /* 0x484: not used by this file (meaning unknown). */
    /* 0x484 */ u8 field_0x484[4];
};
CHECK_SIZEOF(MotionImpl, 0x488);

struct StateFunctions {
    /* 0x00 */ MotionImpl::StateFunction preUpdate;
    /* 0x0C */ MotionImpl::StateFunction postUpdate;
};
CHECK_SIZEOF(StateFunctions, 0x18);

struct MotionState {
    /* 0x00 */ int state;
    /* 0x04 */ int motion;
    /* 0x08 */ int nextMotion;
    /* 0x0C */ int handPair;
    /* 0x10 */ const StateFunctions *functions;
};
CHECK_SIZEOF(MotionState, 0x14);

static StateFunctions s_defaultFunctions = {&MotionImpl::PreUpdateDefault,
                                            &MotionImpl::PostUpdateDefault};
static StateFunctions s_speedBlendFunctions = {&MotionImpl::PreUpdateSpeedBlend, 0};
static StateFunctions s_directionalJumpFunctions = {&MotionImpl::PreUpdateDirectionalJump, 0};
static StateFunctions s_spinFunctions = {0, &MotionImpl::PostUpdateSpin};
static StateFunctions s_damageFunctions = {0, &MotionImpl::PostUpdateDamage};

/* The two pairs of ids that the hand task looks up with the NPC's resource key (meaning
 * unknown). */
static const int s_handIds[2][2] = {{3, 5}, {4, 6}};

static const int s_nodeIds[14] = {
    -1, -2, 30, 24, 24, 28, 28, 44, 43, 48, 47, 40, -1, -1,
};

static const MotionState s_motionStates[17] = {
    {0, 17, -1, 0, &s_defaultFunctions},
    {1, -1, -1, 0, &s_speedBlendFunctions},
    {9, 3, 4, 1, &s_defaultFunctions},
    {5, 19, -1, 1, &s_defaultFunctions},
    {6, 13, -1, 0, &s_defaultFunctions},
    {7, -1, -1, 0, &s_directionalJumpFunctions},
    {12, 20, -1, 0, &s_spinFunctions},
    {3, 23, -1, 0, &s_defaultFunctions},
    {4, 24, -1, 0, &s_defaultFunctions},
    {38, 13, -1, 0, &s_defaultFunctions},
    {11, 11, -1, 1, &s_defaultFunctions},
    {41, 8, -1, 0, &s_damageFunctions},
    {29, 25, -1, 0, &s_defaultFunctions},
    {30, 1, -1, 0, &s_defaultFunctions},
    {8, 2, -1, 0, &s_defaultFunctions},
    {46, 26, -1, 0, &s_defaultFunctions},
    {48, 0, 0, 0, 0},
};

/* The motion pairs that PreUpdateSpeedBlend chooses by the value at 0x438: below 1, below 2, below
 * 3 and the rest (meaning unknown). */
static const int s_speedBlendMotions[4][2] = {{17, 35}, {35, 30}, {30, 27}, {27, 31}};

static inline const MotionState *FindMotionState(int state) {
    const MotionState *entry = s_motionStates;
    while (entry->state < 48) {
        if (entry->state == state) {
            return entry;
        }
        entry++;
    }
    return &s_motionStates[0];
}

/* The hand task is created with this task as its parent; this destructor does not delete it, and
 * Task::~Task only unlinks this task from its own parent. */
MotionImpl::~MotionImpl() {
    NpcMotion::DestroyModel(m_model);
    m_model = 0;
    if (field_0x3E8 != 0) {
        stMtnDestroyPlayWork(field_0x3E8);
    }
    field_0x3E8 = 0;
}

void MotionImpl::Update(float dt) {
    PlayerMotion::Update(dt);
    switch (m_state) {
    case 0:
        if (TrySetup()) {
            m_state = 1;
        }
        break;
    case 1:
        UpdateMotion(dt);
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

    const MotionState *entry = FindMotionState(field_0x42C);
    if (entry->motion >= 0) {
        field_0x420[0] = entry->motion + (field_0x3E0 - 1);
        field_0x420[1] = -1;
    }

    m_preUpdateFn = entry->functions->preUpdate;
    m_postUpdateFn = entry->functions->postUpdate;
    field_0x450 = 0;
    m_npcOwner->m_motionWorkFlags.Clear();
    if (m_hand != 0) {
        m_hand->fn_80070CAC(entry->handPair);
    }
}

/* Precondition: whenever bit 2 of field_0x60 is set (by UpdateMotion), m_model must be non-null. */
void MotionImpl::UnkSlot3(std::vector<void *> &objects) {
    if (field_0x60.Test(2)) {
        objects.push_back(m_model->GetClump());
        if (m_hand != 0) {
            m_hand->fn_80070CD0(objects);
        }
    }
}

/* Preconditions: m_npcOwner must be non-null; on the active motion-work path (field_0x3E8 != 0),
 * m_npcOwner's state pointer at 0x290 must be non-null because fn_80073908 reads its float at 0x8
 * without a null check; and when PlayerBase::IsHidden() remains false at the end of the update,
 * m_npcOwner->m_ground must be non-null because fn_803563D0 reads its isFound immediately. */
void MotionImpl::UpdateMotion(float dt) {
    field_0x60.Reset(2);
    UpdateVisibility();
    if (m_npcOwner->IsHidden()) {
        return;
    }

    if (field_0x3E8 != 0) {
        Vector3 vec = m_npcOwner.get()->fn_8007378C();
        if (m_preUpdateFn != 0) {
            (this->*m_preUpdateFn)();
        }
        SyncBeforeStep(vec);
        stMtnUpdatePlayWork(field_0x3E8);
        field_0x60.Set(2);

        if (m_npcOwner.get()->fn_80073908() < 1.0f) {
            Matrix34 mat = m_npcOwner->fn_80073844();
            if (m_model != 0) {
                m_model->Update(&mat);
            }
        } else {
            if (m_model != 0) {
                m_model->Update();
            }
        }

        fn_800A9EA0();
        SyncAfterStep(vec);
        if (m_postUpdateFn != 0) {
            (this->*m_postUpdateFn)();
        }
    }

    m_npcOwner->UpdateGround();
    if (!m_npcOwner->IsHidden()) {
        fn_803563D0(m_npcOwner->m_ground, 4.0f);
    }
}

void MotionImpl::PreUpdateDefault() {
    switch (field_0x450) {
    case 0:
        if (field_0x440[0] == field_0x420[0]) {
            fn_800A9F9C(0.0f);
        }
        field_0x450++;
        break;
    }
}

void MotionImpl::PostUpdateDefault() {
    switch (field_0x450) {
    case 1: {
        const MotionState *entry = FindMotionState(field_0x42C);
        if (entry->nextMotion >= 0) {
            if (fn_800A9E1C(m_npcOwner)) {
                field_0x420[0] = entry->nextMotion + (field_0x3E0 - 1);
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
void MotionImpl::PreUpdateSpeedBlend() {
    float value = field_0x438;
    int first;
    int second;
    int phase;

    if (value < 1.0f) {
        field_0x448 = value;
        first = s_speedBlendMotions[0][0];
        second = s_speedBlendMotions[0][1];
        phase = 1;
        field_0x43C = 1.0f;
    } else if (value < 2.0f) {
        field_0x448 = value - 1.0f;
        first = s_speedBlendMotions[1][0];
        second = s_speedBlendMotions[1][1];
        phase = 2;
        field_0x43C = 1.0f;
    } else if (value < 3.0f) {
        field_0x448 = value - 2.0f;
        first = s_speedBlendMotions[2][0];
        second = s_speedBlendMotions[2][1];
        phase = 3;
        field_0x43C = 1.0f;
    } else {
        field_0x448 = value - 3.0f;
        first = s_speedBlendMotions[3][0];
        second = s_speedBlendMotions[3][1];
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
 * m_owner->m_up, normalises the perpendicular component, and selects motion 21, 29 or 28 (relative
 * to field_0x3E0) from GetRelativeDirection. In phase 1, once fn_800A9E1C(m_owner) returns true,
 * switches to motion 23 with blend time 10.0f. */
void MotionImpl::PreUpdateDirectionalJump() {
    switch (field_0x450) {
    case 0: {
        Vector3 dir;
        fn_8040F990(0, &dir, m_owner->field_0x18, m_owner->m_up);
        dir.Normalize();
        switch (GetRelativeDirection(m_owner, dir)) {
        case DIRECTION_FRONT:
        case DIRECTION_BACK:
            field_0x420[0] = 21 + (field_0x3E0 - 1);
            break;
        case DIRECTION_RIGHT:
            field_0x420[0] = 29 + (field_0x3E0 - 1);
            break;
        case DIRECTION_LEFT:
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

/* Precondition: m_npcOwner must be non-null once the first motion has reached its target. When the
 * motion at 0x440 equals the one requested at 0x420 and fn_800A9E1C returns true, clears bit 3 of
 * the owner's m_motionWorkFlags, requests motion 22 alone (relative to the base at 0x3E0) and sets
 * 0x430 to 0.0f and 0x43C to 1.0f. */
void MotionImpl::PostUpdateSpin() {
    switch (field_0x450) {
    case 0:
        if (field_0x440[0] == field_0x420[0]) {
            if (fn_800A9E1C(m_npcOwner)) {
                m_npcOwner->m_motionWorkFlags.Reset(3);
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

/* Precondition: m_npcOwner must be non-null. Requests motion 9 (relative to the base at 0x3E0) once
 * fn_800A9E1C returns true, then motion 10 once the owner's status bit OnGround is set; both steps
 * clear bit 3 of the owner's m_motionWorkFlags. */
void MotionImpl::PostUpdateDamage() {
    switch (field_0x450) {
    case 0:
        if (fn_800A9E1C(m_npcOwner)) {
            m_npcOwner->m_motionWorkFlags.Reset(3);
            field_0x420[0] = 9 + (field_0x3E0 - 1);
            field_0x450++;
        }
        break;
    case 1:
        m_npcOwner->m_motionWorkFlags.Reset(3);
        if (m_npcOwner->m_status.Test(PlayerStatus::OnGround)) {
            field_0x420[0] = 10 + (field_0x3E0 - 1);
            field_0x450++;
        }
        break;
    }
}

/* UnkSlot13 and UnkSlot14 check the model and the hand task but pass the model's clump straight to
 * objRpClumpForAllAtomicsToRender or objRpClumpForAllAtomicsToHide, whose traversal reads the
 * clump's word at 0x8 (USA 0x80456C70): a non-null model must hold a live clump. */
void MotionImpl::UnkSlot13() {
    if (field_0x60.Test(3)) {
        field_0x60.Reset(3);
        if (m_model != 0) {
            objRpClumpForAllAtomicsToRender(m_model->GetClump());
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
            objRpClumpForAllAtomicsToHide(m_model->GetClump());
        }
        if (m_hand != 0) {
            m_hand->fn_80070C40();
        }
    }
}

/* Preconditions: m_npcOwner must be non-null and ResourceManager::Instance() must
 * return a valid resource manager. The hand allocation is unchecked: the set-up call reads through
 * it. Setup invariant: whenever field_0x3E8 is created non-null, m_model must also be created
 * non-null before reaching UpdateMotion and UnkSlot3, because UpdateMotion sets bit 2 of field_0x60
 * solely on field_0x3E8 != 0 and UnkSlot3 dereferences m_model unconditionally when bit 2 is set.
 */
void MotionImpl::Setup() {
    ResourceManager *res = ResourceManager::Instance();
    int key = m_npcOwner->GetResourceKey();
    unsigned int boneId = res->GetBoneId(key, 8);
    field_0x3E0 = res->GetMotionId(key, 9);
    field_0x3E8 = stMtnCreatePlayWork(boneId, 2);
    m_model = NpcMotion::CreateModel(m_npcOwner, field_0x3E8, key, 2);
    m_hand = new NpcHand(this, m_npcOwner);
    m_hand->fn_80070C88(key, s_handIds, 2, GetMaterialParam());
    SetNodes(s_nodeIds);
}

NpcMotion *CreateMotion(Task *parent, const boost::shared_ptr<Npc> &owner) {
    return new MotionImpl(parent, owner);
}

} // namespace Sonic
} // namespace Npc
} // namespace Player
