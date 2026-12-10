/* Player::Npc::Tails::Tail (class name and Task base from RTTI) and its private implementation
 * object UnkTailImpl_8032D0FC. File name inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/TailsTail.h"
#include "Game/Npc.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerMotion.h"
#include "Game/UnkWeaponModel_800631FC.h"
#include "Game/fn_8040_vector_types.h"

namespace Player {
namespace Npc {
namespace Tails {

/* The tail model's description: one part with 21 sub-part records (meanings of the words as
 * described in UnkWeaponModel_800631FC.h). */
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

/* Tail's implementation object (placeholder name; method names inferred from their bodies).
 * Requirements: owner must be non-null and have a motion (field_0x230). The matrix pointer of
 * that motion's record 12 is cached at 0xC when this object is built and dereferenced without a
 * check at every update while the model exists, so it must be non-null and stay valid while this
 * object lives. Each update with a model also calls the owner's fn_80073908 before either matrix
 * path, which reads the float at 0x8 of the state object at the owner's 0x290 (USA (GUPE8P)
 * 0x80073908) without a check, so that state object must exist. */
class UnkTailImpl_8032D0FC {
  public:
    UnkTailImpl_8032D0FC(const boost::shared_ptr<Npc> &owner,
                         const Unk801A35ACParameters *parameters);
    ~UnkTailImpl_8032D0FC();

    void Update(float dt);
    void LoadModel(const Unk801A35ACParameters *parameters);
    void UpdateModel(float dt);

    /* 0x0 */ boost::shared_ptr<Npc> m_owner;
    /* 0x8: null until LoadModel, and null when the model's allocation failed. */
    /* 0x8 */ UnkWeaponModel_800631FC *m_model;
    /* 0xC: the matrix of the owner's motion record 12. */
    /* 0xC */ Fn8040Matrix34 *m_nodeMatrix;

  private:
    /* Copying is disabled: this object deletes the model at 0x8. Declared and not defined. */
    UnkTailImpl_8032D0FC(const UnkTailImpl_8032D0FC &);
    UnkTailImpl_8032D0FC &operator=(const UnkTailImpl_8032D0FC &);
};
CHECK_SIZEOF(UnkTailImpl_8032D0FC, 0x10);

UnkTailImpl_8032D0FC::UnkTailImpl_8032D0FC(const boost::shared_ptr<Npc> &owner,
                                           const Unk801A35ACParameters *parameters)
    : m_owner(owner), m_model(0) {
    LoadModel(parameters);
    m_nodeMatrix = m_owner.get()->field_0x230->fn_800AA760(12)->field_0x0;
}

/* Matching workaround: boost::checked_delete<UnkTailImpl_8032D0FC> is kept out of line (USA
 * (GUPE8P) 0x8032CEB4) by -inline noauto only when ~UnkTailImpl_8032D0FC is compiled with
 * auto_inline on, as in PlayerShadowMotionHand.cpp. Revisit if a cleaner inline trigger is found. */
#pragma auto_inline on
UnkTailImpl_8032D0FC::~UnkTailImpl_8032D0FC() {
    if (m_model != 0) {
        delete m_model;
        m_model = 0;
    }
}
#pragma auto_inline reset

void UnkTailImpl_8032D0FC::Update(float dt) {
    UpdateModel(dt);
}

void UnkTailImpl_8032D0FC::LoadModel(const Unk801A35ACParameters *parameters) {
    m_model = new UnkWeaponModel_800631FC(fn_80078C4C(m_owner.get()), &s_tailModel);
    if (m_model != 0) {
        fn_8006310C(m_model, parameters);
    }
}

/* Places the model at the node matrix, carried through the owner's matrix from fn_80073844 while
 * fn_80073908 returns less than 1.0f, then advances it by dt. */
void UnkTailImpl_8032D0FC::UpdateModel(float dt) {
    if (m_model != 0) {
        Fn8040Matrix34 matrix;
        if (m_owner.get()->fn_80073908() < 1.0f) {
            matrix = fn_8001E044(m_owner->fn_80073844(), *m_nodeMatrix);
        } else {
            matrix = *m_nodeMatrix;
        }
        fn_800632C4(m_model, &matrix);
        fn_800632A0(m_model, dt);
    }
}

Tail::Tail(Task *parent, const boost::shared_ptr<Npc> &owner,
           const Unk801A35ACParameters *parameters)
    : Task(parent), m_impl(new UnkTailImpl_8032D0FC(owner, parameters)) {
    m_name = "Tail";
}

Tail::~Tail() {}

void Tail::Update(float dt) {
    m_impl->Update(dt);
}

void Tail::fn_8032CDD8(std::vector<void *> &) {}

void Tail::fn_8032CD90(int arg) {
    if (m_impl->m_model != 0) {
        fn_80063258(m_impl->m_model, arg);
        fn_8006327C(m_impl->m_model);
    }
}

void Tail::fn_8032CD60() {
    if (m_impl->m_model != 0) {
        fn_80063130(m_impl->m_model);
    }
}

void Tail::fn_8032CD30() {
    if (m_impl->m_model != 0) {
        fn_80063154(m_impl->m_model);
    }
}

} // namespace Tails
} // namespace Npc
} // namespace Player
