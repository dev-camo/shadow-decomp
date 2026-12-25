/* Player::Npc::EggMonitor::MotionImpl (class name from RTTI): motion task for the EggMonitor NPC,
 * which drives five models. File name inferred from the class (it follows the same layout as
 * Game/DoomsEyeMotion.cpp). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/EggMonitorMotion.h"

#include "Game/NpcMotion.h"
/* Matching workaround: CharaColliBaseCharInfo.h is included for the CharaColliBase RTTI data that
 * its never-called stand-in function emits; the original unit's .rodata, .data and .sdata start
 * with that name, base list and record (0x804EC0B8, 0x805427D0, 0x805E9160 in USA (GUPE8P)), and
 * without the include all three are missing. This file does not use CharaColliBase directly.
 * Revisit when the original inline function behind that RTTI data is found. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_80015A7C.h"
#include "Game/ClumpUtility.h"
#include "Game/UpdateClumpUVAnim.h"
#include "Game/MotionControl.h"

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

    /* Releases the five models and the motion work (name inferred). The North American Xbox release
     * has this function at 0xB19B0, where only the destructor calls it. The destructor expands it
     * here (USA (GUPE8P) 0x801FDE7C to 0x801FDEC8): this DOL has no copy. */
    void Release() {
        for (int i = 0; i < 5; i++) {
            NpcMotion::DestroyModel(m_models[i]);
            m_models[i] = 0;
        }
        if (field_0x3E8 != 0) {
            stMtnDestroyPlayWork(field_0x3E8);
        }
        field_0x3E8 = 0;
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

    /* 0x460 */ int m_state;
    /* 0x464 */ StateFunction m_preUpdateFn;
    /* 0x470 */ StateFunction m_postUpdateFn;
    /* 0x47C */ Unk80015A7C *m_models[5];
};
CHECK_SIZEOF(MotionImpl, 0x490);

struct StateFunctions {
    /* 0x00 */ MotionImpl::StateFunction preUpdate;
    /* 0x0C */ MotionImpl::StateFunction postUpdate;
};
CHECK_SIZEOF(StateFunctions, 0x18);

struct MotionState {
    /* 0x00 */ int state;
    /* 0x04 */ int motion;
    /* 0x08 */ int nextMotion;
    /* 0x0C: read by no code in this file; hand-task motion files pass this word to NpcHand. */
    /* 0x0C */ int field_0xC;
    /* 0x10 */ const StateFunctions *functions;
};
CHECK_SIZEOF(MotionState, 0x14);

static StateFunctions s_defaultFunctions = {&MotionImpl::PreUpdateDefault,
                                            &MotionImpl::PostUpdateDefault};

/* One value per model, passed to NpcMotion::CreateModel, which looks it up with the NPC's
 * resource key through UnkResourceManager_800122D4::GetData (meaning unknown). */
static const int s_modelIds[5] = {5, 6, 7, 8, 9};

static const int s_nodeIds[14] = {
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
};

static const MotionState s_motionStates[4] = {
    {0, 1, -1, 0, &s_defaultFunctions},
    {1, 1, -1, 0, &s_defaultFunctions},
    {46, 2, -1, 0, &s_defaultFunctions},
    {48, 0, 0, 0, 0},
};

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

MotionImpl::~MotionImpl() {
    Release();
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
 * m_npcOwner->field_0x278 must be non-null because fn_803563D0 reads its byte at 0x24
 * immediately. */
/* Update calls this only in state 1. Unless the owner's first fn_80073A20 check returns early, it
 * ends by calling UpdateClumpUVAnim with dt and -1.0f for every model whose clump is non-null. */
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

        SyncAfterStep(vec);
        if (m_postUpdateFn != 0) {
            (this->*m_postUpdateFn)();
        }
    }

    m_npcOwner->fn_80079860();
    if (!m_npcOwner->fn_80073A20()) {
        fn_803563D0(m_npcOwner->field_0x278, 2.0f);
    }

    for (int i = 0; i < 5; i++) {
        if (m_models[i] != 0 && m_models[i]->field_0x0 != 0) {
            UpdateClumpUVAnim(m_models[i]->field_0x0, dt, -1.0f);
        }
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

/* UnkSlot13 and UnkSlot14 check each model but pass its clump straight to
 * objRpClumpForAllAtomicsToRender or objRpClumpForAllAtomicsToHide, whose traversal reads the
 * clump's word at 0x8 (USA 0x80456C70): every non-null model must hold a live clump. */
void MotionImpl::UnkSlot13() {
    if (field_0x60.Test(3)) {
        field_0x60.Reset(3);
        for (int i = 0; i < 5; i++) {
            if (m_models[i] != 0) {
                objRpClumpForAllAtomicsToRender(m_models[i]->field_0x0);
            }
        }
    }
}

void MotionImpl::UnkSlot14() {
    if (!field_0x60.Test(3)) {
        field_0x60.Set(3);
        for (int i = 0; i < 5; i++) {
            if (m_models[i] != 0) {
                objRpClumpForAllAtomicsToHide(m_models[i]->field_0x0);
            }
        }
    }
}

/* Preconditions: m_npcOwner must be non-null and UnkResourceManager_800122D4::Instance() must
 * return a valid resource manager. NpcMotion::CreateModel may return null for a model: the uses in
 * this file check the model, and the destructor passes it to NpcMotion::DestroyModel, which checks
 * it itself. */
void MotionImpl::Setup() {
    UnkResourceManager_800122D4 *res = UnkResourceManager_800122D4::Instance();
    int key = m_npcOwner->fn_80078C4C();
    unsigned int boneId = res->GetBoneId(key, 11);
    field_0x3E0 = res->GetMotionId(key, 12);
    field_0x3E8 = stMtnCreatePlayWork(boneId, 2);
    for (int i = 0; i < 5; i++) {
        m_models[i] = NpcMotion::CreateModel(m_npcOwner, field_0x3E8, key, s_modelIds[i]);
    }
    SetNodes(s_nodeIds);
}

MotionImpl *CreateMotion(Task *parent, const boost::shared_ptr<Npc> &owner) {
    return new MotionImpl(parent, owner);
}

} // namespace EggMonitor
} // namespace Npc
} // namespace Player
