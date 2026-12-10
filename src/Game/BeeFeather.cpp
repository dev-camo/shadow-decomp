/* Player::Npc::Bee::Feather (class name and Task base from RTTI) and its private implementation
 * object UnkFeatherImpl_8032D4C0. File name inferred from the class. It has the shape of
 * Game/TailsTail.cpp without the model parameters. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/BeeFeather.h"
#include "Game/Npc.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerMotion.h"
#include "Game/UnkWeaponModel_800631FC.h"
#include "Game/fn_8040_vector_types.h"

namespace Player {
namespace Npc {
namespace Bee {

/* The feather model's description: one part with one sub-part record (meanings of the words as
 * described in UnkWeaponModel_800631FC.h). */
static const UnkWeaponModelSubPart_80063828 s_featherSubParts[1] = {
    {11, 14, 0},
};

static const UnkWeaponModelPart_8006465C s_featherParts[1] = {
    {-1, -1, 3, 10, s_featherSubParts, 1},
};

static const UnkWeaponModelDesc_8006465C s_featherModel = {s_featherParts, 1, 0, 0};

/* Feather's implementation object (placeholder name; method names inferred from their bodies).
 * Requirements: owner must be non-null and have a motion (field_0x230). The matrix pointer of
 * that motion's record 12 is cached at 0xC when this object is built and dereferenced without a
 * check at every update while the model exists, so it must be non-null and stay valid while this
 * object lives. Each update with a model also calls the owner's fn_80073908 before either matrix
 * path, which reads the float at 0x8 of the state object at the owner's 0x290 (USA (GUPE8P)
 * 0x80073908) without a check, so that state object must exist. */
class UnkFeatherImpl_8032D4C0 {
  public:
    UnkFeatherImpl_8032D4C0(const boost::shared_ptr<Npc> &owner);
    ~UnkFeatherImpl_8032D4C0();

    void Update(float dt);
    void LoadModel();
    void UpdateModel(float dt);

    /* 0x0 */ boost::shared_ptr<Npc> m_owner;
    /* 0x8: null until LoadModel, and null when the model's allocation failed. */
    /* 0x8 */ UnkWeaponModel_800631FC *m_model;
    /* 0xC: the matrix of the owner's motion record 12. */
    /* 0xC */ Fn8040Matrix34 *m_nodeMatrix;

  private:
    /* Copying is disabled: this object deletes the model at 0x8. Declared and not defined. */
    UnkFeatherImpl_8032D4C0(const UnkFeatherImpl_8032D4C0 &);
    UnkFeatherImpl_8032D4C0 &operator=(const UnkFeatherImpl_8032D4C0 &);
};
CHECK_SIZEOF(UnkFeatherImpl_8032D4C0, 0x10);

UnkFeatherImpl_8032D4C0::UnkFeatherImpl_8032D4C0(const boost::shared_ptr<Npc> &owner)
    : m_owner(owner), m_model(0) {
    LoadModel();
    m_nodeMatrix = m_owner.get()->field_0x230->fn_800AA760(12)->field_0x0;
}

/* Matching workaround: boost::checked_delete<UnkFeatherImpl_8032D4C0> is kept out of line (USA
 * (GUPE8P) 0x8032D298) by -inline noauto only when ~UnkFeatherImpl_8032D4C0 is compiled with
 * auto_inline on, as in PlayerShadowMotionHand.cpp. Revisit if a cleaner inline trigger is found. */
#pragma auto_inline on
UnkFeatherImpl_8032D4C0::~UnkFeatherImpl_8032D4C0() {
    if (m_model != 0) {
        delete m_model;
        m_model = 0;
    }
}
#pragma auto_inline reset

void UnkFeatherImpl_8032D4C0::Update(float dt) {
    UpdateModel(dt);
}

void UnkFeatherImpl_8032D4C0::LoadModel() {
    m_model = new UnkWeaponModel_800631FC(fn_80078C4C(m_owner.get()), &s_featherModel);
}

/* Places the model at the node matrix, carried through the owner's matrix from fn_80073844 while
 * fn_80073908 returns less than 1.0f, then advances it by dt. */
void UnkFeatherImpl_8032D4C0::UpdateModel(float dt) {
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

Feather::Feather(Task *parent, const boost::shared_ptr<Npc> &owner)
    : Task(parent), m_impl(new UnkFeatherImpl_8032D4C0(owner)) {
    m_name = "Feather";
}

Feather::~Feather() {}

void Feather::Update(float dt) {
    m_impl->Update(dt);
}

void Feather::fn_8032D1BC(std::vector<void *> &) {}

void Feather::fn_8032D18C() {
    if (m_impl->m_model != 0) {
        fn_80063130(m_impl->m_model);
    }
}

void Feather::fn_8032D15C() {
    if (m_impl->m_model != 0) {
        fn_80063154(m_impl->m_model);
    }
}

} // namespace Bee
} // namespace Npc
} // namespace Player
