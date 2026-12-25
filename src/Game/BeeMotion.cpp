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
#include "Game/ClumpUtility.h"
#include "Game/MotionControl.h"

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
    virtual void Setup();

    /* Private state and update helpers (names inferred). */
    void UpdateMotion(float dt);
    void PreUpdateDefault();
    void PostUpdateDefault();
    void PreUpdateSpeedBlend();
    /* 0x460 */ int m_state;
    /* 0x464 */ StateFunction m_preUpdateFn;
    /* 0x470 */ StateFunction m_postUpdateFn;
    /* 0x47C */ Unk80015A7C *m_model;
    /* 0x480 */ NpcHand *m_hand;
    /* 0x484 */ Feather *m_feather;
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

/* Pairs of ids that the hand task looks up with the NPC's resource key (meaning unknown). */
static const int s_handIds[2][2] = {{4, 6}, {5, 7}};

static const int s_nodeIds[14] = {
    -1, -1, -1, 24, 24, 28, 28, -1, -1, -1, -1, -1, 1100, -1,
};

static const MotionState s_motionStates[3] = {
    {0, -1, -1, 0, &s_speedBlendFunctions},
    {46, 10, -1, 0, &s_defaultFunctions},
    {48, 0, 0, 0, 0},
};

/* The motion pairs that PreUpdateSpeedBlend chooses by the value at 0x438: below 1, below 2 and the
 * rest (meanings unknown). The fourth row is zero and never read. */
static const int s_speedBlendMotions[4][2] = {{8, 12}, {12, 11}, {11, 13}};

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

/* The hand and feather tasks are created with this task as their parent; this destructor does not
 * delete them, and Task::~Task only unlinks this task from its own parent. */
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

    const MotionState *entry = FindMotionState(field_0x42C);
    if (entry->motion >= 0) {
        field_0x420[0] = entry->motion + (field_0x3E0 - 1);
        field_0x420[1] = -1;
    }

    m_preUpdateFn = entry->functions->preUpdate;
    m_postUpdateFn = entry->functions->postUpdate;
    field_0x450 = 0;
    m_npcOwner->field_0xB4.Clear();
    if (m_hand != 0) {
        m_hand->fn_80070CAC(entry->handPair);
    }
}

/* Precondition: whenever bit 2 of field_0x60 is set (by UpdateMotion), m_model must be non-null. */
void MotionImpl::UnkSlot3(std::vector<void *> &objects) {
    if (field_0x60.Test(2)) {
        void *clump = m_model->field_0x0;
        objects.push_back(clump);
        if (m_hand != 0) {
            m_hand->fn_80070CD0(objects);
        }
        if (m_feather != 0) {
            m_feather->CollectClumps(objects);
        }
    }
}

/* Preconditions: m_npcOwner must be non-null; on the active motion-work path (field_0x3E8 != 0),
 * m_npcOwner's state pointer at 0x290 must be non-null because fn_80073908 reads its float at 0x8
 * without a null check; and when fn_80073A20() remains false at the end of the update,
 * m_npcOwner->field_0x278 must be non-null because fn_803563D0 reads its byte at 0x24
 * immediately. */
void MotionImpl::UpdateMotion(float dt) {
    field_0x60.Reset(2);
    UpdateVisibility();
    if (m_npcOwner->fn_80073A20()) {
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
                m_model->fn_80015954(&mat);
            }
        } else {
            if (m_model != 0) {
                m_model->fn_800159AC();
            }
        }

        SyncAfterStep(vec);
        if (m_postUpdateFn != 0) {
            (this->*m_postUpdateFn)();
        }
    }

    m_npcOwner->fn_80079860();
    if (!m_npcOwner->fn_80073A20()) {
        fn_803563D0(m_npcOwner->field_0x278, 2.0f);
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

/* Chooses the motion pair and phase 1-3 by the value at 0x438 (below 1, below 2, then the rest)
 * and stores the value less the band's start at 0x448 (not limited in the last band). When the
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
    } else {
        field_0x448 = value - 2.0f;
        first = s_speedBlendMotions[2][0];
        second = s_speedBlendMotions[2][1];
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

/* UnkSlot13 and UnkSlot14 check the model, the hand task and the feather task but pass the model's
 * clump straight to objRpClumpForAllAtomicsToRender or objRpClumpForAllAtomicsToHide, whose
 * traversal reads the clump's word at 0x8 (USA 0x80456C70): a non-null model must hold a live
 * clump. */
void MotionImpl::UnkSlot13() {
    if (field_0x60.Test(3)) {
        field_0x60.Reset(3);
        if (m_model != 0) {
            objRpClumpForAllAtomicsToRender(m_model->field_0x0);
        }
        if (m_hand != 0) {
            m_hand->fn_80070C64();
        }
        if (m_feather != 0) {
            m_feather->Show();
        }
    }
}

void MotionImpl::UnkSlot14() {
    if (!field_0x60.Test(3)) {
        field_0x60.Set(3);
        if (m_model != 0) {
            objRpClumpForAllAtomicsToHide(m_model->field_0x0);
        }
        if (m_hand != 0) {
            m_hand->fn_80070C40();
        }
        if (m_feather != 0) {
            m_feather->Hide();
        }
    }
}

/* Preconditions: m_npcOwner must be non-null and UnkResourceManager_800122D4::Instance() must
 * return a valid resource manager. The hand allocation is unchecked: the set-up call reads through
 * it. The feather allocation is stored as is; the other methods check it. The feather task caches
 * the matrix pointer of record 12 of the owner's registered motion (field_0x230, set by
 * PlayerMotion's constructor; this task unless another motion of the same owner was constructed
 * after it) and its updates dereference that pointer without a check while its model exists (see
 * BeeFeather.cpp). For this task, record 12 is node 1100 (s_nodeIds[12]): SetNodes leaves its
 * matrix null when stMtnGetNodeTransform finds no transform and does not touch the records at all
 * without motion work. So the owner's registered motion must hold a live matrix in record 12 when
 * the feather task is created here, and that matrix must stay valid through the feather task's
 * updates. Setup invariant: whenever field_0x3E8 is created non-null, m_model must also be created
 * non-null before reaching UpdateMotion and UnkSlot3, because UpdateMotion sets bit 2 of field_0x60
 * solely on field_0x3E8 != 0 and UnkSlot3 dereferences m_model unconditionally when bit 2 is
 * set. */
void MotionImpl::Setup() {
    UnkResourceManager_800122D4 *res = UnkResourceManager_800122D4::Instance();
    int key = m_npcOwner->fn_80078C4C();
    unsigned int boneId = res->GetBoneId(key, 9);
    field_0x3E0 = res->GetMotionId(key, 11);
    field_0x3E8 = stMtnCreatePlayWork(boneId, 2);
    m_model = NpcMotion::CreateModel(m_npcOwner, field_0x3E8, key, 2);
    SetNodes(s_nodeIds);
    m_hand = new NpcHand(this, m_npcOwner);
    m_hand->fn_80070C88(key, s_handIds, 2, GetMaterialParam());
    m_feather = new Feather(this, m_npcOwner);
}

MotionImpl *CreateMotion(Task *parent, const boost::shared_ptr<Npc> &owner) {
    return new MotionImpl(parent, owner);
}

} // namespace Bee
} // namespace Npc
} // namespace Player
