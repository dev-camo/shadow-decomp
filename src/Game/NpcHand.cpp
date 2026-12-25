/* Game/NpcHand.cpp (class Player::Npc::NpcHand from RTTI; USA (GUPE8P) 0x80070C40..0x80072030).
 * Holds pairs of hand clumps for an NPC, switches which pair is attached to the RenderWare world,
 * and updates the active pair's frame matrices from the NPC's motion bones. */
#include "Game/NpcHand.h"
#include "Game/AngleConversion.h"
#include "Game/Npc.h"
#include "Game/PlayerMotion.h"
#include "Game/SetClumpWorld.h"
#include "Game/ToRwMatrix.h"
#include "Game/UnkResource_80012700.h"
#include "Game/ClumpUtility.h"
#include "Game/MaterialParam.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80169350.h"
#include "Game/fn_8040_vector_types.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include "layout_check.h"

using Player::PlayerMotion;
using Player::UnkMotionRecord_800AAB74;
using Player::Npc::Npc;

/* Pimpl for Player::Npc::NpcHand (placeholder name after its constructor; it has no RTTI; member
 * and method names inferred from their bodies). */
class UnkNpcHandImpl_80071508 {
  public:
    /* A pair of hand clumps and whether they are currently added to a RenderWare world
     * (name inferred). */
    struct HandPair {
        HandPair() {
            clumps[0] = NULL;
            clumps[1] = NULL;
            active = false;
        }
        ~HandPair();

        void Hide() {
            if (active) {
                for (int i = 0; i < 2; i++) {
                    if (clumps[i] != NULL) {
                        RpWorld *world = RpClumpGetWorld(clumps[i]);
                        if (world != NULL) {
                            RpWorldRemoveClump(world, clumps[i]);
                        }
                    }
                }
                active = false;
            }
        }

        void Show();

        /* 0x0 */ RpClump *clumps[2];
        /* 0x8 */ bool active;
    };

    UnkNpcHandImpl_80071508(const boost::shared_ptr<Npc> &owner);
    ~UnkNpcHandImpl_80071508();

    void Update();
    void AppendCurrentClumps(std::vector<void *> &objects);
    void SetCurrent(int pairIndex);
    void Load(int resourceKey, const int (*idPairs)[2], int count, MaterialParam *parameters);
    void Show();
    void Hide();
    void UpdateTransform();
    void Clear();

  private:
    /* 0x00 */ boost::shared_ptr<Npc> m_owner;
    /* 0x08 */ std::vector<HandPair> m_pairs;
    /* 0x14 */ int m_current;
};
CHECK_SIZEOF(UnkNpcHandImpl_80071508::HandPair, 0xC);
CHECK_SIZEOF(UnkNpcHandImpl_80071508, 0x18);

/* Copies share the clumps, and destroying any copy removes them from their world when active. */
UnkNpcHandImpl_80071508::HandPair::~HandPair() {
    Hide();
}

void UnkNpcHandImpl_80071508::HandPair::Show() {
    if (!active) {
        for (int i = 0; i < 2; i++) {
            if (clumps[i] != NULL) {
                int worldIndex = fn_80169350(fn_80169364(clumps[i]));
                RpWorld *world = UnkManager_8003A840::Instance()->GetWorld(worldIndex);
                if (world != NULL) {
                    SetClumpWorld(world, clumps[i]);
                }
            }
        }
        active = true;
    }
}

UnkNpcHandImpl_80071508::UnkNpcHandImpl_80071508(const boost::shared_ptr<Npc> &owner)
    : m_owner(owner), m_current(0) {}

UnkNpcHandImpl_80071508::~UnkNpcHandImpl_80071508() {
    Clear();
}

void UnkNpcHandImpl_80071508::Update() {
    UpdateTransform();
}

void UnkNpcHandImpl_80071508::AppendCurrentClumps(std::vector<void *> &objects) {
    for (int i = 0; i < 2; i++) {
        objects.push_back(m_pairs[m_current].clumps[i]);
    }
}

void UnkNpcHandImpl_80071508::SetCurrent(int pairIndex) {
    if (pairIndex < static_cast<int>(m_pairs.size())) {
        m_pairs[m_current].Hide();
        m_current = pairIndex;
        m_pairs[m_current].Show();
        UpdateTransform();
    }
}

void UnkNpcHandImpl_80071508::Load(int resourceKey, const int (*idPairs)[2], int count,
                                   MaterialParam *parameters) {
    Clear();
    m_pairs.reserve(count);
    UnkResourceManager_800122D4 *resMgr = UnkResourceManager_800122D4::Instance();
    for (int i = 0; i < count; i++) {
        HandPair pair;
        pair.clumps[0] = static_cast<RpClump *>(resMgr->GetData(resourceKey, idPairs[i][0]));
        pair.clumps[1] = static_cast<RpClump *>(resMgr->GetData(resourceKey, idPairs[i][1]));
        SetClumpMaterialParam(pair.clumps[0], parameters);
        SetClumpMaterialParam(pair.clumps[1], parameters);
        m_pairs.push_back(pair);
    }
}

void UnkNpcHandImpl_80071508::Show() {
    m_pairs[m_current].Show();
}

void UnkNpcHandImpl_80071508::Hide() {
    m_pairs[m_current].Hide();
}

/* Updates the current pair's two clump frames from motion bones 5 and 3 (requires non-null
 * m_owner, valid m_current entry with non-null clumps and frames, and non-null bone records and
 * matrices when m_owner->field_0x230 is non-null). */
void UnkNpcHandImpl_80071508::UpdateTransform() {
    PlayerMotion *motion = m_owner->field_0x230;
    if (motion == NULL) {
        return;
    }
    static const float s_angles[2] = {DegreesToRadians(180.0f), DegreesToRadians(90.0f)};
    UnkMotionRecord_800AAB74 *bones[2];
    bones[0] = motion->fn_800AA760(5);
    bones[1] = motion->fn_800AA760(3);

    Matrix34 baseMatrix;
    if (m_owner->fn_80073908() < 1.0f) {
        baseMatrix = m_owner->fn_80073844();
    } else {
        baseMatrix.SetIdentity();
    }

    for (int i = 0; i < 2; i++) {
        RwFrame *frame = static_cast<RwFrame *>(m_pairs[m_current].clumps[i]->object.parent);
        Matrix34 mat = *bones[i]->field_0x0;
        mat.RotateZ(s_angles[i]);
        mat = baseMatrix * mat;
        frame->modelling = ToRwMatrix(mat);
        RwFrameUpdateObjects(frame);
    }
}

void UnkNpcHandImpl_80071508::Clear() {
    while (m_pairs.size() != 0) {
        std::vector<HandPair>::iterator it = m_pairs.begin();
        it->Hide();
        m_pairs.erase(it);
    }
}

namespace Player {
namespace Npc {

NpcHand::NpcHand(Task *parent, const boost::shared_ptr<Npc> &owner)
    : Task(parent), m_impl(new UnkNpcHandImpl_80071508(owner)) {
    m_name = "NpcHand";
}

NpcHand::~NpcHand() {}

void NpcHand::Update(float) {
    m_impl->Update();
}

void NpcHand::fn_80070CD0(std::vector<void *> &objects) {
    m_impl->AppendCurrentClumps(objects);
}

void NpcHand::fn_80070CAC(int pairIndex) {
    m_impl->SetCurrent(pairIndex);
}

void NpcHand::fn_80070C88(int resourceKey, const int (*idPairs)[2], int count,
                          MaterialParam *parameters) {
    m_impl->Load(resourceKey, idPairs, count, parameters);
}

void NpcHand::fn_80070C64() {
    m_impl->Show();
}

void NpcHand::fn_80070C40() {
    m_impl->Hide();
}

} // namespace Npc
} // namespace Player
