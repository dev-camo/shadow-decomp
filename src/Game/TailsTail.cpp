/* Player::Npc::Tails::Tail (class name and Task base from RTTI) and its private implementation
 * object TailImpl. File name inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/TailsTail.h"
#include "Game/Npc.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerMotion.h"
#include "Game/WeaponModel.h"
#include "Game/fn_8040_vector_types.h"

namespace Player {
namespace Npc {
namespace Tails {

/* The tail model's description: one part with 21 sub-part records (meanings of the words as
 * described in WeaponModel.h). */
static const UnkWeaponModelSubPart_80063828 s_tailSubParts[21] = {
    {11, 31, 0},  {11, 22, 1},  {11, 23, 2},  {11, 24, 3},  {11, 25, 4},  {11, 26, 5},
    {11, 27, 6},  {11, 28, 7},  {11, 29, 8},  {11, 30, 9},  {11, 32, 10}, {11, 33, 11},
    {11, 34, 12}, {11, 35, 13}, {11, 36, 14}, {11, 37, 15}, {11, 42, 16}, {11, 39, 17},
    {11, 38, 18}, {11, 40, 19}, {11, 41, 20},
};

static const UnkWeaponModelPart_8006465C s_tailParts[1] = {
    {-1, -1, 3, 10, s_tailSubParts, 21},
};

static const UnkWeaponModelDesc_8006465C s_tailModel = {s_tailParts, 1, 0, 0};

/* Tail's implementation object (name inferred; method names inferred from their bodies).
 * Requirements: owner must be non-null and have a motion (field_0x230). The matrix pointer of
 * that motion's record 12 is cached at 0xC when this object is built and dereferenced without a
 * check at every update while the model exists, so it must be non-null and stay valid while this
 * object lives. Each update with a model also calls the owner's fn_80073908 before either matrix
 * path, which reads the float at 0x8 of the state object at the owner's 0x290 (USA (GUPE8P)
 * 0x80073908) without a check, so that state object must exist. */
class TailImpl {
  public:
    TailImpl(const boost::shared_ptr<Npc> &owner, const Unk801A35ACParameters *parameters);
    ~TailImpl();

    void Update(float dt);
    void LoadModel(const Unk801A35ACParameters *parameters);
    void UpdateModel(float dt);

    /* 0x0 */ boost::shared_ptr<Npc> m_owner;
    /* 0x8: null until LoadModel, and null when the model's allocation failed. */
    /* 0x8 */ WeaponModel *m_model;
    /* 0xC: the matrix of the owner's motion record 12. */
    /* 0xC */ Matrix34 *m_nodeMatrix;

  private:
    /* Copying is disabled: this object deletes the model at 0x8. Declared and not defined. */
    TailImpl(const TailImpl &);
    TailImpl &operator=(const TailImpl &);
};
CHECK_SIZEOF(TailImpl, 0x10);

TailImpl::TailImpl(const boost::shared_ptr<Npc> &owner, const Unk801A35ACParameters *parameters)
    : m_owner(owner), m_model(0) {
    LoadModel(parameters);
    m_nodeMatrix = m_owner.get()->field_0x230->fn_800AA760(12)->field_0x0;
}

TailImpl::~TailImpl() {
    if (m_model != 0) {
        delete m_model;
        m_model = 0;
    }
}

void TailImpl::Update(float dt) {
    UpdateModel(dt);
}

void TailImpl::LoadModel(const Unk801A35ACParameters *parameters) {
    m_model = new WeaponModel(m_owner->fn_80078C4C(), &s_tailModel);
    if (m_model != 0) {
        m_model->fn_8006310C(parameters);
    }
}

/* Places the model at the node matrix, carried through the owner's matrix from fn_80073844 while
 * fn_80073908 returns less than 1.0f, then advances it by dt. */
void TailImpl::UpdateModel(float dt) {
    if (m_model != 0) {
        Matrix34 matrix;
        if (m_owner.get()->fn_80073908() < 1.0f) {
            matrix = m_owner->fn_80073844() * *m_nodeMatrix;
        } else {
            matrix = *m_nodeMatrix;
        }
        m_model->fn_800632C4(&matrix);
        m_model->fn_800632A0(dt);
    }
}

Tail::Tail(Task *parent, const boost::shared_ptr<Npc> &owner,
           const Unk801A35ACParameters *parameters)
    : Task(parent), m_impl(new TailImpl(owner, parameters)) {
    m_name = "Tail";
}

Tail::~Tail() {}

void Tail::Update(float dt) {
    m_impl->Update(dt);
}

void Tail::CollectClumps(std::vector<void *> &) {}

void Tail::SetMotion(int motion) {
    if (m_impl->m_model != 0) {
        m_impl->m_model->fn_80063258(motion);
        m_impl->m_model->fn_8006327C();
    }
}

void Tail::Show() {
    if (m_impl->m_model != 0) {
        m_impl->m_model->fn_80063130();
    }
}

void Tail::Hide() {
    if (m_impl->m_model != 0) {
        m_impl->m_model->fn_80063154();
    }
}

} // namespace Tails
} // namespace Npc
} // namespace Player
