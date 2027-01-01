/* Player::Npc::Tails::Tail (class name and Task base from RTTI) and its private implementation
 * object TailImpl. The file name is inferred from the class, with the prefix Npc (see
 * NpcBehaviorFirstMeet.cpp). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Player/Npc/NpcTailsTail.h"
#include "Game/Common/CharacterFile.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/Player/Npc/NpcMotionId.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Math/Geometry.h"

namespace Player {
namespace Npc {
namespace Tails {

/* The tail model's description: one part with a record for each Tail::Motion (meanings of the words
 * as described in WeaponModel.h). Each motion goes on with itself. TailsMotionId counts from 1 and
 * the offsets from 0. */
static const WeaponModelMotionDesc s_tailMotions[Tail::MOTION_COUNT] = {
    {TailsFile::TAILS_MTP, TAILSTAIL_IDLE - 1, Tail::MOTION_IDLE},
    {TailsFile::TAILS_MTP, TAILSTAIL_ATC - 1, Tail::MOTION_ATC},
    {TailsFile::TAILS_MTP, TAILSTAIL_BREAK_A - 1, Tail::MOTION_BREAK_A},
    {TailsFile::TAILS_MTP, TAILSTAIL_BREAK_B - 1, Tail::MOTION_BREAK_B},
    {TailsFile::TAILS_MTP, TAILSTAIL_BREAK_C - 1, Tail::MOTION_BREAK_C},
    {TailsFile::TAILS_MTP, TAILSTAIL_DAM_M_A - 1, Tail::MOTION_DAM_M_A},
    {TailsFile::TAILS_MTP, TAILSTAIL_DAM_M_B - 1, Tail::MOTION_DAM_M_B},
    {TailsFile::TAILS_MTP, TAILSTAIL_DAM_M_C - 1, Tail::MOTION_DAM_M_C},
    {TailsFile::TAILS_MTP, TAILSTAIL_EDGE_OTTO - 1, Tail::MOTION_EDGE_OTTO},
    {TailsFile::TAILS_MTP, TAILSTAIL_FW_JUMP - 1, Tail::MOTION_FW_JUMP},
    {TailsFile::TAILS_MTP, TAILSTAIL_JUMP_A - 1, Tail::MOTION_JUMP_A},
    {TailsFile::TAILS_MTP, TAILSTAIL_JUMP_B - 1, Tail::MOTION_JUMP_B},
    {TailsFile::TAILS_MTP, TAILSTAIL_JUMP_C - 1, Tail::MOTION_JUMP_C},
    {TailsFile::TAILS_MTP, TAILSTAIL_JUMP_D - 1, Tail::MOTION_JUMP_D},
    {TailsFile::TAILS_MTP, TAILSTAIL_JUMP_E - 1, Tail::MOTION_JUMP_E},
    {TailsFile::TAILS_MTP, TAILSTAIL_MEET - 1, Tail::MOTION_MEET},
    {TailsFile::TAILS_MTP, TAILSTAIL_WALK - 1, Tail::MOTION_WALK},
    {TailsFile::TAILS_MTP, TAILSTAIL_SLOW_RUN - 1, Tail::MOTION_SLOW_RUN},
    {TailsFile::TAILS_MTP, TAILSTAIL_MID_RUN - 1, Tail::MOTION_MID_RUN},
    {TailsFile::TAILS_MTP, TAILSTAIL_TOP_RUN - 1, Tail::MOTION_TOP_RUN},
    {TailsFile::TAILS_MTP, TAILSTAIL_TRAP_JUMP - 1, Tail::MOTION_TRAP_JUMP},
};

static const WeaponModelPartDesc s_tailParts[1] = {
    {-1, -1, TailsFile::TAILSTAIL_DFF, TailsFile::TAILSTAIL_BON, s_tailMotions, Tail::MOTION_COUNT},
};

static const WeaponModelDesc s_tailModel = {s_tailParts, 1, 0, 0};

/* Tail's implementation object (name inferred; method names inferred from their bodies).
 * Requirements: owner must be non-null and have a motion (m_motion). The matrix of that motion's
 * node NODE_EXTRA_1 is kept at 0xC when this object is built and dereferenced without a check at
 * every update while the model exists, so it must be non-null and stay valid while this object
 * lives. */
class TailImpl {
  public:
    TailImpl(const boost::shared_ptr<Npc> &owner, const MaterialParam *parameters);
    ~TailImpl();

    void Update(float dt);
    void LoadModel(const MaterialParam *parameters);
    void UpdateModel(float dt);

    /* 0x0 */ boost::shared_ptr<Npc> m_owner;
    /* 0x8: null until LoadModel, and null when the model's allocation failed. */
    /* 0x8 */ WeaponModel *m_model;
    /* 0xC: the matrix of the node NODE_EXTRA_1 of the owner's motion. */
    /* 0xC */ Matrix34 *m_nodeMatrix;

  private:
    /* Copying is disabled: this object deletes the model at 0x8. Declared and not defined. */
    TailImpl(const TailImpl &);
    TailImpl &operator=(const TailImpl &);
};
CHECK_SIZEOF(TailImpl, 0x10);

TailImpl::TailImpl(const boost::shared_ptr<Npc> &owner, const MaterialParam *parameters)
    : m_owner(owner), m_model(0) {
    LoadModel(parameters);
    m_nodeMatrix = m_owner->m_motion->GetNode(PlayerMotion::NODE_EXTRA_1)->matrix;
}

TailImpl::~TailImpl() {
    if (m_model) {
        delete m_model;
        m_model = 0;
    }
}

void TailImpl::Update(float dt) {
    UpdateModel(dt);
}

void TailImpl::LoadModel(const MaterialParam *parameters) {
    m_model = new WeaponModel(m_owner->GetResourceKey(), &s_tailModel);
    if (m_model) {
        m_model->SetMaterialParam(parameters);
    }
}

/* Places the model at the node matrix, through the owner's GetDisappearMatrix unless the owner is
 * gone, and advances it by dt. */
void TailImpl::UpdateModel(float dt) {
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

Tail::Tail(Task *parent, const boost::shared_ptr<Npc> &owner, const MaterialParam *parameters)
    : Task(parent), m_impl(new TailImpl(owner, parameters)) {
    m_name = "Tail";
}

Tail::~Tail() {}

void Tail::Update(float dt) {
    m_impl->Update(dt);
}

void Tail::CollectClumps(std::vector<void *> &) {}

void Tail::SetMotion(Motion motion) {
    if (m_impl->m_model) {
        m_impl->m_model->SetMotion(motion);
        m_impl->m_model->EnableMotionLoop();
    }
}

void Tail::Show() {
    if (m_impl->m_model) {
        m_impl->m_model->Show();
    }
}

void Tail::Hide() {
    if (m_impl->m_model) {
        m_impl->m_model->Hide();
    }
}

} // namespace Tails
} // namespace Npc
} // namespace Player
