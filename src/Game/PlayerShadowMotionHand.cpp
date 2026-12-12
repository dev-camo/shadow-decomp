/* Player::Shadow::MotionHand (class name and Task base from RTTI) and its private implementation
 * object UnkMotionHandImpl_800B0C3C. File name inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/PlayerShadowMotionHand.h"
#include "Game/AngleConversion.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerShadowMotion.h"
#include "Game/SetClumpWorld.h"
#include "Game/SharedConstants.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_80015A7C.h"
#include "Game/fn_80038198.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80169350.h"
#include "Game/fn_80410630_pack.h"
#include "Game/fn_804157E8_motion_control.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"

namespace Player {
namespace Shadow {

namespace {

/* Hand model DFF name and bone-pack index (-1 when the model has no motion play work; names
 * inferred). */
struct HandModelInfo {
    /* 0x0 */ const char *name;
    /* 0x4 */ s32 bonIndex;
};
CHECK_SIZEOF(HandModelInfo, 0x8);

/* Motion IDs (1-based offset from field_0x230BaseId, or -1 for none) for the left and right hands and
 * the next state index to enter when the motion finishes (names inferred). */
struct HandMotionEntry {
    /* 0x0 */ s32 motionIds[2];
    /* 0x8 */ s32 nextState;
};
CHECK_SIZEOF(HandMotionEntry, 0xC);

static const HandModelInfo s_handModelInfo[5] = {
    {"SHADOW_HAND_L.DFF", 0},      {"SHADOW_HAND_R.DFF", 1},    {"SHADOW_HAND_GUN.DFF", -1},
    {"SHADOW_HAND_SWORD.DFF", -1}, {"SHADOW_HAND_BAR.DFF", -1},
};

static const HandMotionEntry s_handMotionTable[15] = {
    {-1, -1, 0},     {0x10, 0x22, 1}, {0x11, 0x23, 2},  {0x12, 0x24, 2},  {0x04, 0x16, 0},
    {0x0C, 0x1E, 5}, {0x05, 0x17, 5}, {0x0A, 0x1C, 7},  {0x06, 0x18, 7},  {0x0E, 0x20, 9},
    {0x0F, 0x21, 9}, {0x01, 0x13, 0}, {0x02, 0x14, 13}, {0x03, 0x15, 13}, {0x12, 0x24, 14},
};

/* Model indices into m_clumps/m_playWorks for each of the 4 hand pairs (left, right). */
static const s32 s_handPairModelIndices[4][2] = {
    {0, 1},
    {2, 1},
    {3, 1},
    {4, 1},
};

/* One hand (left or right) within a hand pair (placeholder layout; names inferred). */
struct HandPart {
    HandPart() : m_anim(0), m_clump(0), m_playWork(0) {}
    ~HandPart() {}

    void Destroy();
    bool Update(int side, const UnkMotionRecord_800AAB74 *record, const float *timeScale);
    void CollectClump(std::vector<void *> &objects);
    void AttachToWorld();
    void Set(RpClump *clump, _stMtnPlayWork *playWork) {
        m_clump = clump;
        m_playWork = playWork;
    }
    void DetachFromWorld() {
        if (m_clump != 0) {
            RpWorld *world = fn_8046256C(m_clump);
            if (world != 0) {
                fn_804623EC(world, m_clump);
            }
        }
    }

    /* 0x0 */ Unk80015A7C *m_anim;
    /* 0x4 */ RpClump *m_clump;
    /* 0x8 */ _stMtnPlayWork *m_playWork;
};
CHECK_SIZEOF(HandPart, 0xC);

void HandPart::Destroy() {
    if (m_clump != 0) {
        RpWorld *world = fn_8046256C(m_clump);
        if (world != 0) {
            fn_804623EC(world, m_clump);
        }
    }
    m_clump = 0;
    m_playWork = 0;
    if (m_anim != 0) {
        delete m_anim;
        m_anim = 0;
    }
}

bool HandPart::Update(int side, const UnkMotionRecord_800AAB74 *record, const float *timeScale) {
    if (m_anim == 0) {
        if (m_clump != 0) {
            RwFrame *frame = reinterpret_cast<RwFrame *>(m_clump->object.parent);
            Fn8040Matrix34 matrix(*record->field_0x0);
            fn_8040B80C(&matrix, DegreesToRadians(180.0f));
            frame->modelling = fn_800591F0(matrix);
            fn_8048722C(frame);
        }
    } else if (record->field_0x0 != 0) {
        Fn8040Matrix34 matrix(*record->field_0x0);
        Fn8040Vector3 offset;
        fn_80415E34(m_playWork, &offset);
        offset = record->field_0x4 - offset;
        fn_80415BDC(m_playWork, &offset);
        Fn8040Matrix34 rwMatrix;
        fn_800163F4(&rwMatrix, &matrix);
        fn_8041734C(m_playWork, &rwMatrix);
        stMtnRequestFrameSpeed(m_playWork, 0, timeScale[1]);
        fn_80415EA4(m_playWork);
        m_anim->fn_800159AC();
        if (stMtnControlWorkFlag(m_playWork, 0, 3, 1) != 0) {
            return true;
        }
    }

    return false;
}

void HandPart::CollectClump(std::vector<void *> &objects) {
    if (m_clump != 0) {
        objects.push_back(m_clump);
    }
}

void HandPart::AttachToWorld() {
    if (m_clump != 0) {
        int worldIndex = fn_80169350(fn_80169364(m_clump));
        RpWorld *world = fn_800593D0(fn_8003A840(), worldIndex);
        if (world != 0) {
            SetClumpWorld(world, m_clump);
        }
    }
}

} // namespace

class UnkMotionHandImpl_800B0C3C {
  public:
    UnkMotionHandImpl_800B0C3C(const boost::shared_ptr<PlayerBase> &owner,
                               const UnkMotionResources_800B0D3C &resources);
    ~UnkMotionHandImpl_800B0C3C();

    void SetMotion(int state, float blendFrames) {
        if (m_targetMotion != state) {
            m_targetMotion = state;
            m_requestedMotion = state;
            m_blendFrames = blendFrames;
        }
    }
    void SetRequestedFrame(float frame) {
        m_requestedFrame = frame;
    }
    void GetPlayWorks(_stMtnPlayWork *&first, _stMtnPlayWork *&second) {
        first = m_playWorks[0];
        second = m_playWorks[1];
    }
    Fn8040Matrix34 *FindNodeMatrix(int nodeId) {
        for (u32 i = 0; i < 5; i++) {
            if (m_playWorks[i] != 0) {
                MotionTransform *transform = fn_80415E70(m_playWorks[i], nodeId);
                if (transform != 0) {
                    return reinterpret_cast<Fn8040Matrix34 *>(transform);
                }
            }
        }
        return 0;
    }

    void Step();
    void CollectClumps(std::vector<void *> &objects);
    void SelectPair(int pairIndex);
    u16 GetMotionId(s32 id) const {
        if (id < 0) {
            return 0xFFFF;
        }
        return static_cast<u16>((m_motionBaseId - 1) + id);
    }
    void ApplyExternal(const UnkExternalMotionArgs_8009A6A4 &args, float arg1);
    void ApplyExternalMotion(u16 leftId, u16 rightId) {
        m_requestedMotion = 14;
        m_targetMotion = 14;
        m_currentMotion = m_requestedMotion;

        fn_80417568(m_pairs[0][0].m_playWork, leftId);
        fn_80417568(m_pairs[0][1].m_playWork, rightId);
        stMtnControlWorkFlag(m_pairs[0][0].m_playWork, 0, 11, 0);
        stMtnControlWorkFlag(m_pairs[0][1].m_playWork, 0, 11, 0);

        for (int i = 0; i < 2; i++) {
            HandPart &part = m_pairs[0][i];
            if (part.m_playWork != 0) {
                stMtnControlWorkFlag(part.m_playWork, 0, 0, 0);
                stMtnControlWorkFlag(part.m_playWork, 0, 1, 0);
            }
        }
    }
    void AttachActivePair();
    void DetachActivePair();
    void ApplyPendingMotion();
    void LoadResources();
    void ReleaseResources();

    /* 0x000 */ boost::shared_ptr<PlayerBase> m_owner;
    /* 0x008 */ s32 m_requestedMotion;
    /* 0x00C */ s32 m_targetMotion;
    /* 0x010 */ s32 m_currentMotion;
    /* 0x014 */ float m_requestedFrame;
    /* 0x018 */ float m_blendFrames;
    /* 0x01C */ u32 m_motionBaseId;
    /* 0x020 */ UnkMotionResources_800B0D3C m_resources;
    /* 0x098 */ HandPart *m_activePair;
    /* 0x09C */ HandPart m_pairs[4][2];
    /* 0x0FC */ RpClump *m_clumps[5];
    /* 0x110 */ _stMtnPlayWork *m_playWorks[5];
};
CHECK_SIZEOF(UnkMotionHandImpl_800B0C3C, 0x124);

UnkMotionHandImpl_800B0C3C::UnkMotionHandImpl_800B0C3C(const boost::shared_ptr<PlayerBase> &owner,
                                                       const UnkMotionResources_800B0D3C &resources)
    : m_owner(owner), m_requestedFrame(-1.0f), m_blendFrames(0.0f), m_motionBaseId(0),
      m_resources(resources), m_activePair(0) {
    for (u32 i = 0; i < 5; i++) {
        m_playWorks[i] = 0;
        m_clumps[i] = 0;
    }

    LoadResources();
    SelectPair(0);
    m_targetMotion = 15;
    m_currentMotion = 15;
    SetMotion(0, 0.0f);
}

/* Matching workaround: boost::checked_delete<UnkMotionHandImpl_800B0C3C> is kept out of line by
 * -inline noauto only when ~UnkMotionHandImpl_800B0C3C is compiled with auto_inline on (same
 * pattern as ThrowObject.cpp, StageCameraManager.cpp, EffectTask.cpp, and DiablonController.cpp).
 * Revisit if a cleaner inline trigger is found. */
#pragma auto_inline on
UnkMotionHandImpl_800B0C3C::~UnkMotionHandImpl_800B0C3C() {
    ReleaseResources();
}
#pragma auto_inline reset

void UnkMotionHandImpl_800B0C3C::Step() {
    if (m_activePair == 0) {
        return;
    }

    if (m_owner->field_0x230 == 0) {
        return;
    }

    PlayerMotion *motion = m_owner->field_0x230;
    bool finished = false;
    UnkMotionRecord_800AAB74 *records[2];
    records[0] = motion->fn_800AA760(5);
    records[1] = motion->fn_800AA760(3);

    ApplyPendingMotion();

    for (int i = 0; i < 2; i++) {
        HandPart &part = m_activePair[i];
        if (m_requestedFrame >= 0.0f) {
            stMtnRequestCurrentFrame(part.m_playWork, 0, m_requestedFrame);
        }
        finished |= part.Update(i, records[i], m_owner->field_0x60);
    }

    m_requestedFrame = -1.0f;
    if (finished) {
        m_requestedMotion = s_handMotionTable[m_currentMotion].nextState;
    }
}

void UnkMotionHandImpl_800B0C3C::CollectClumps(std::vector<void *> &objects) {
    if (m_activePair != 0) {
        for (int i = 0; i < 2; i++) {
            m_activePair[i].CollectClump(objects);
        }
    }
}

void UnkMotionHandImpl_800B0C3C::SelectPair(int pairIndex) {
    HandPart *nextPair = m_pairs[pairIndex];
    if (m_activePair == nextPair) {
        return;
    }

    if (m_activePair != 0) {
        m_activePair[0].DetachFromWorld();
        m_activePair[1].DetachFromWorld();
    }

    m_activePair = nextPair;
    if (m_activePair != 0) {
        m_activePair[0].AttachToWorld();
        m_activePair[1].AttachToWorld();

        if (m_owner->field_0x230 != 0) {
            PlayerMotion *motion = m_owner->field_0x230;
            float zero[2];
            zero[0] = 0.0f;
            zero[1] = 0.0f;
            UnkMotionRecord_800AAB74 *records[2];
            records[0] = motion->fn_800AA760(5);
            records[1] = motion->fn_800AA760(3);
            for (int i = 0; i < 2; i++) {
                m_activePair[i].Update(i, records[i], zero);
            }
        }
    }

    if (m_owner->fn_80073A20()) {
        DetachActivePair();
    }
}

void UnkMotionHandImpl_800B0C3C::ApplyExternal(const UnkExternalMotionArgs_8009A6A4 &args,
                                               float arg1) {
    (void)arg1;
    ApplyExternalMotion(static_cast<u16>(args.field_0x4), static_cast<u16>(args.field_0x8));
}

void UnkMotionHandImpl_800B0C3C::AttachActivePair() {
    if (m_activePair != 0) {
        m_activePair[0].AttachToWorld();
        m_activePair[1].AttachToWorld();
    }
}

void UnkMotionHandImpl_800B0C3C::DetachActivePair() {
    if (m_activePair != 0) {
        m_activePair[0].DetachFromWorld();
        m_activePair[1].DetachFromWorld();
    }
}

void UnkMotionHandImpl_800B0C3C::ApplyPendingMotion() {
    if (m_currentMotion == m_requestedMotion) {
        return;
    }

    for (int i = 0; i < 2; i++) {
        HandPart &part = m_pairs[0][i];
        if (part.m_playWork != 0) {
            if (m_blendFrames > 1.0f) {
                stMtnPrepareBlendWithTarget(part.m_playWork, 0, -1, -1);
                stMtnRequestBlendFrame(part.m_playWork, 0, m_blendFrames);
            }

            fn_80417568(part.m_playWork,
                        GetMotionId(s_handMotionTable[m_requestedMotion].motionIds[i]));
            stMtnControlWorkFlag(part.m_playWork, 0, 0, 0);
            stMtnControlWorkFlag(part.m_playWork, 0, 11, 0);
            if (m_requestedMotion == s_handMotionTable[m_requestedMotion].nextState) {
                stMtnControlWorkFlag(part.m_playWork, 0, 1, 0);
            }
        }
    }

    m_currentMotion = m_requestedMotion;
    m_blendFrames = 0.0f;
}

void UnkMotionHandImpl_800B0C3C::LoadResources() {
    u32 bonIds[2];
    UnkResourceManager_800122D4 *resMgr = UnkResourceManager_800122D4::Instance();
    fn_80078C4C(m_owner.get());

    bonIds[0] = fn_80410630("lte.bon");
    bonIds[1] = fn_80410630("rte.bon");

    m_motionBaseId =
        resMgr->GetMotionId(m_resources.field_0x68.field_0x0, m_resources.field_0x68.field_0x4);

    for (u32 i = 0; i < 5; i++) {
        m_playWorks[i] = 0;
        if (m_resources.field_0x8[i].field_0x4 >= 0) {
            m_clumps[i] = static_cast<RpClump *>(resMgr->GetData(
                m_resources.field_0x8[i].field_0x0, m_resources.field_0x8[i].field_0x4));
        }
        if (m_clumps[i] != 0) {
            m_clumps[i] = fn_80457090(m_clumps[i]);
            if (m_owner->field_0x230 != 0) {
                fn_80038198(m_clumps[i], m_owner->field_0x230->fn_800AA584());
            }
            s32 bonIndex = s_handModelInfo[i].bonIndex;
            if (bonIndex >= 0) {
                m_playWorks[i] = fn_8041B908(bonIds[bonIndex], 1);
            }
        }
    }

    for (int p = 0; p < 4; p++) {
        for (int s = 0; s < 2; s++) {
            HandPart &part = m_pairs[p][s];
            s32 modelIdx = s_handPairModelIndices[p][s];
            part.Set(m_clumps[modelIdx], m_playWorks[modelIdx]);
            if (part.m_clump != 0 && part.m_playWork != 0) {
                part.m_anim = new Unk80015A7C(part.m_clump, part.m_playWork);
            } else {
                part.m_anim = 0;
            }
        }
    }
}

void UnkMotionHandImpl_800B0C3C::ReleaseResources() {
    for (int p = 0; p < 4; p++) {
        for (int s = 0; s < 2; s++) {
            m_pairs[p][s].Destroy();
        }
    }

    for (u32 i = 0; i < 5; i++) {
        fn_8041B884(m_playWorks[i]);
        m_playWorks[i] = 0;
        if (m_clumps[i] != 0) {
            RpWorld *world = fn_8046256C(m_clumps[i]);
            if (world != 0) {
                fn_804623EC(world, m_clumps[i]);
            }
            fn_80457468(m_clumps[i]);
            m_clumps[i] = 0;
        }
    }

    m_activePair = 0;
}

MotionHand::MotionHand(Task *parent, const boost::shared_ptr<PlayerBase> &owner,
                       const UnkMotionResources_800B0D3C &resources)
    : Task(parent), m_impl(new UnkMotionHandImpl_800B0C3C(owner, resources)) {
    m_name = "MotionHand";
}

MotionHand::~MotionHand() {}

void MotionHand::Update(float dt) {
    (void)dt;
}

void MotionHand::fn_800B01E4() {
    m_impl->Step();
}

void MotionHand::fn_800B01C0(std::vector<void *> &objects) {
    m_impl->CollectClumps(objects);
}

void MotionHand::fn_800B019C(int arg0) {
    m_impl->SelectPair(arg0);
}

void MotionHand::fn_800B0148(int arg0, float arg1) {
    m_impl->SetMotion(arg0, arg1);
}

void MotionHand::fn_800B0124(const UnkExternalMotionArgs_8009A6A4 &arg0, float arg1) {
    m_impl->ApplyExternal(arg0, arg1);
}

void MotionHand::fn_800B00F0(float arg0) {
    m_impl->SetRequestedFrame(arg0);
}

Fn8040Matrix34 *MotionHand::fn_800B0084(int nodeId) {
    return m_impl.get()->FindNodeMatrix(nodeId);
}

void MotionHand::fn_800B0038(_stMtnPlayWork *&first, _stMtnPlayWork *&second) {
    m_impl->GetPlayWorks(first, second);
}

void MotionHand::fn_800B0014() {
    m_impl->AttachActivePair();
}

void MotionHand::fn_800AFFF0() {
    m_impl->DetachActivePair();
}

} // namespace Shadow
} // namespace Player
