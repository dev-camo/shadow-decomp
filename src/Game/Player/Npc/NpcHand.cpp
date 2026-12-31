/* NpcHand.cpp (file name inferred from the class; USA (GUPE8P) 0x80070C40..0x80072030). */
#include "Game/Player/Npc/NpcHand.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/System/SetClumpWorld.h"
#include "Game/Math/ToRwMatrix.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/System/ClumpUtility.h"
#include "Game/System/MaterialParam.h"
#include "Game/System/LandManager.h"
#include "Game/Gadget/ClumpAttribute.h"
#include "Game/Math/Geometry.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include "layout_check.h"

namespace Player {
namespace Npc {

/* See NpcHand.h, which describes what the methods of NpcHand do with these members (names
 * inferred). */
class NpcHandImpl {
  public:
    /* The clumps of the two hands and whether they are in a RenderWare world (name inferred). */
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
                    if (clumps[i]) {
                        RpWorld *world = RpClumpGetWorld(clumps[i]);
                        if (world) {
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

    NpcHandImpl(const boost::shared_ptr<Npc> &owner);
    ~NpcHandImpl();

    void Update();
    void CollectClumps(std::vector<void *> &objects);
    void SelectPair(int pairIndex);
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
CHECK_SIZEOF(NpcHandImpl::HandPair, 0xC);
CHECK_SIZEOF(NpcHandImpl, 0x18);

/* Copies share the clumps, and destroying any copy removes them from their world when active. */
NpcHandImpl::HandPair::~HandPair() {
    Hide();
}

void NpcHandImpl::HandPair::Show() {
    if (!active) {
        for (int i = 0; i < 2; i++) {
            if (clumps[i]) {
                WorldIndex worldIndex = GetWorldIndex(GetClumpWorldParm(clumps[i]));
                RpWorld *world = LandManager::Instance()->GetWorld(worldIndex);
                if (world) {
                    SetClumpWorld(world, clumps[i]);
                }
            }
        }
        active = true;
    }
}

NpcHandImpl::NpcHandImpl(const boost::shared_ptr<Npc> &owner) : m_owner(owner), m_current(0) {}

NpcHandImpl::~NpcHandImpl() {
    Clear();
}

void NpcHandImpl::Update() {
    UpdateTransform();
}

void NpcHandImpl::CollectClumps(std::vector<void *> &objects) {
    for (int i = 0; i < 2; i++) {
        objects.push_back(m_pairs[m_current].clumps[i]);
    }
}

void NpcHandImpl::SelectPair(int pairIndex) {
    if (pairIndex < static_cast<int>(m_pairs.size())) {
        m_pairs[m_current].Hide();
        m_current = pairIndex;
        m_pairs[m_current].Show();
        UpdateTransform();
    }
}

void NpcHandImpl::Load(int resourceKey, const int (*idPairs)[2], int count,
                       MaterialParam *parameters) {
    Clear();
    m_pairs.reserve(count);
    ResourceManager *resMgr = ResourceManager::Instance();
    for (int i = 0; i < count; i++) {
        HandPair pair;
        pair.clumps[0] = static_cast<RpClump *>(resMgr->GetData(resourceKey, idPairs[i][0]));
        pair.clumps[1] = static_cast<RpClump *>(resMgr->GetData(resourceKey, idPairs[i][1]));
        SetClumpMaterialParam(pair.clumps[0], parameters);
        SetClumpMaterialParam(pair.clumps[1], parameters);
        m_pairs.push_back(pair);
    }
}

void NpcHandImpl::Show() {
    m_pairs[m_current].Show();
}

void NpcHandImpl::Hide() {
    m_pairs[m_current].Hide();
}

/* Places the clumps of the selected pair at the motion's nodes NODE_LEFT_HAND and NODE_RIGHT_HAND,
 * each turned about its z axis, and flattens them while the NPC disappears. It does nothing without
 * a motion. Not checked: that a pair is loaded, m_owner, the clumps and their frames, and the
 * matrices of the nodes. */
void NpcHandImpl::UpdateTransform() {
    PlayerMotion *motion = m_owner->m_motion;
    if (!motion) {
        return;
    }
    static const float s_angles[2] = {DegreesToRadians(180.0f), DegreesToRadians(90.0f)};
    PlayerMotionNode *nodes[2];
    nodes[0] = motion->GetNode(PlayerMotion::NODE_LEFT_HAND);
    nodes[1] = motion->GetNode(PlayerMotion::NODE_RIGHT_HAND);

    Matrix34 baseMatrix;
    if (m_owner->GetDisappearRatio() < 1.0f) {
        baseMatrix = m_owner->GetDisappearMatrix();
    } else {
        baseMatrix.SetIdentity();
    }

    for (int i = 0; i < 2; i++) {
        RwFrame *frame = static_cast<RwFrame *>(m_pairs[m_current].clumps[i]->object.parent);
        Matrix34 mat = *nodes[i]->matrix;
        mat.RotateZ(s_angles[i]);
        mat = baseMatrix * mat;
        frame->modelling = ToRwMatrix(mat);
        RwFrameUpdateObjects(frame);
    }
}

void NpcHandImpl::Clear() {
    while (m_pairs.size() != 0) {
        std::vector<HandPair>::iterator it = m_pairs.begin();
        it->Hide();
        m_pairs.erase(it);
    }
}

NpcHand::NpcHand(Task *parent, const boost::shared_ptr<Npc> &owner)
    : Task(parent), m_impl(new NpcHandImpl(owner)) {
    m_name = "NpcHand";
}

NpcHand::~NpcHand() {}

void NpcHand::Update(float) {
    m_impl->Update();
}

void NpcHand::CollectClumps(std::vector<void *> &objects) {
    m_impl->CollectClumps(objects);
}

void NpcHand::SelectPair(int pairIndex) {
    m_impl->SelectPair(pairIndex);
}

void NpcHand::Load(int resourceKey, const int (*idPairs)[2], int count, MaterialParam *parameters) {
    m_impl->Load(resourceKey, idPairs, count, parameters);
}

void NpcHand::Show() {
    m_impl->Show();
}

void NpcHand::Hide() {
    m_impl->Hide();
}

} // namespace Npc
} // namespace Player
