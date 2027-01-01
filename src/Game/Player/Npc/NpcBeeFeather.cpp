/* Player::Npc::Bee::Feather (class name and Task base from RTTI) and its private implementation
 * object FeatherImpl. The file name is inferred from the class, with the prefix Npc (see
 * NpcBehaviorFirstMeet.cpp). Its place in the North American Xbox release does not confirm the
 * name: there the class (0xB4E40) stands behind Bee's motion (0xB4750), but NpcBeeFeather.cpp would
 * sort in front of NpcBeeMotion.cpp. The file has the shape of NpcTailsTail.cpp without the model
 * parameters. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Player/Npc/NpcBeeFeather.h"
#include "Game/Common/CharacterFile.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/Player/Npc/NpcMotionId.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Math/Geometry.h"

namespace Player {
namespace Npc {
namespace Bee {

/* The feather model's description: one part with one motion record (meanings of the words as
 * described in WeaponModel.h). BeeMotionId counts from 1 and the offset from 0. */
static const WeaponModelMotionDesc s_featherMotions[1] = {
    {BeeFile::BEE_MTP, BEEWING_RUN - 1, 0},
};

static const WeaponModelPartDesc s_featherParts[1] = {
    {-1, -1, BeeFile::BEEWING_DFF, BeeFile::BEEWING_BON, s_featherMotions, 1},
};

static const WeaponModelDesc s_featherModel = {s_featherParts, 1, 0, 0};

/* Feather's implementation object (name inferred; method names inferred from their bodies).
 * Requirements: owner must be non-null and have a motion (m_motion). The matrix of that motion's
 * node NODE_EXTRA_1 is kept at 0xC when this object is built and dereferenced without a check at
 * every update while the model exists, so it must be non-null and stay valid while this object
 * lives. */
class FeatherImpl {
  public:
    FeatherImpl(const boost::shared_ptr<Npc> &owner);
    ~FeatherImpl();

    void Update(float dt);
    void LoadModel();
    void UpdateModel(float dt);

    /* 0x0 */ boost::shared_ptr<Npc> m_owner;
    /* 0x8: null until LoadModel, and null when the model's allocation failed. */
    /* 0x8 */ WeaponModel *m_model;
    /* 0xC: the matrix of the node NODE_EXTRA_1 of the owner's motion. */
    /* 0xC */ Matrix34 *m_nodeMatrix;

  private:
    /* Copying is disabled: this object deletes the model at 0x8. Declared and not defined. */
    FeatherImpl(const FeatherImpl &);
    FeatherImpl &operator=(const FeatherImpl &);
};
CHECK_SIZEOF(FeatherImpl, 0x10);

FeatherImpl::FeatherImpl(const boost::shared_ptr<Npc> &owner) : m_owner(owner), m_model(0) {
    LoadModel();
    m_nodeMatrix = m_owner->m_motion->GetNode(PlayerMotion::NODE_EXTRA_1)->matrix;
}

FeatherImpl::~FeatherImpl() {
    if (m_model) {
        delete m_model;
        m_model = 0;
    }
}

void FeatherImpl::Update(float dt) {
    UpdateModel(dt);
}

void FeatherImpl::LoadModel() {
    m_model = new WeaponModel(m_owner->GetResourceKey(), &s_featherModel);
}

/* Places the model at the node matrix, through the owner's GetDisappearMatrix unless the owner is
 * gone, and advances it by dt. */
void FeatherImpl::UpdateModel(float dt) {
    if (m_model) {
        Matrix34 matrix;
        if (m_owner->GetDisappearRatio() < 1.0f) {
            matrix = m_owner->GetDisappearMatrix() * *m_nodeMatrix;
        } else {
            matrix = *m_nodeMatrix;
        }
        m_model->SetMatrix(&matrix);
        m_model->Update(dt);
    }
}

Feather::Feather(Task *parent, const boost::shared_ptr<Npc> &owner)
    : Task(parent), m_impl(new FeatherImpl(owner)) {
    m_name = "Feather";
}

Feather::~Feather() {}

void Feather::Update(float dt) {
    m_impl->Update(dt);
}

void Feather::CollectClumps(std::vector<void *> &) {}

void Feather::Show() {
    if (m_impl->m_model) {
        m_impl->m_model->Show();
    }
}

void Feather::Hide() {
    if (m_impl->m_model) {
        m_impl->m_model->Hide();
    }
}

} // namespace Bee
} // namespace Npc
} // namespace Player
