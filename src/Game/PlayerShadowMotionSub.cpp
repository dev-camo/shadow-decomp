/* Player::Shadow::MotionSub (USA (GUPE8P) 0x8034F66C-0x8034FD04). File named after the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first); the state's functions come first and are emitted after the task's. */
#include "Game/PlayerShadowMotionSub.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerMotion.h"
#include "Game/SetClumpWorld.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_80038198.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80169350.h"
#include "rw/rpworld.h"

namespace Player {
namespace Shadow {

/* One model of a variant: the owner's motion node it follows and the resource to clone (a node
 * of 0xE or more means no model). */
struct UnkMotionSubModel_80511C20 {
    /* 0x0 */ int node;
    /* 0x4 */ int resource;
};

/* The three models of each of the four variants fn_8034F890 selects. */
static const UnkMotionSubModel_80511C20 lbl_80511C20[4][3] = {
    {{2, 5}, {5, 8}, {5, 9}},
    {{2, 5}, {5, 8}, {5, 9}},
    {{2, 5}, {5, 8}, {0xE, -1}},
    {{2, 5}, {5, 8}, {0xE, -1}},
};

class UnkMotionSubImpl_8034FBFC {
  public:
    UnkMotionSubImpl_8034FBFC(const boost::shared_ptr<PlayerBase> &owner, int variant);
    ~UnkMotionSubImpl_8034FBFC();

    /* Removes the models from their worlds. */
    void RemoveFromWorlds() {
        for (int i = 0; i < 3; i++) {
            if (m_clumps[i] != 0) {
                RpWorld *world = fn_8046256C(m_clumps[i]);
                if (world != 0) {
                    fn_804623EC(world, m_clumps[i]);
                }
            }
        }
    }
    void PlaceModels();
    void CollectModels(std::vector<void *> &objects);
    void AddToWorlds();

    /* 0x00 */ boost::shared_ptr<PlayerBase> m_owner;
    /* 0x08 */ UnkMotionRecord_800AAB74 *m_nodes[3];
    /* 0x14 */ RpClump *m_clumps[3];
};

UnkMotionSubImpl_8034FBFC::UnkMotionSubImpl_8034FBFC(const boost::shared_ptr<PlayerBase> &owner,
                                                     int variant)
    : m_owner(owner) {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    int key = fn_80078C4C(m_owner.get());
    const UnkMotionSubModel_80511C20 *model = lbl_80511C20[variant];
    for (int i = 0; i < 3; model++, i++) {
        if (model->node < 0xE) {
            m_nodes[i] = m_owner->field_0x230->fn_800AA760(model->node);
            m_clumps[i] = static_cast<RpClump *>(resources->GetData(key, model->resource));
        } else {
            m_nodes[i] = 0;
            m_clumps[i] = 0;
        }
        if (m_clumps[i] != 0) {
            m_clumps[i] = fn_80457090(m_clumps[i]);
            fn_80038198(m_clumps[i], m_owner->field_0x230->fn_800AA584());
        }
    }
    AddToWorlds();
}

/* Matching workaround: #pragma auto_inline on/reset around the state's destructor keeps
 * boost::checked_delete<UnkMotionSubImpl_8034FBFC> out of line (USA (GUPE8P) 0x8034F804), as in
 * Game/AdvRealSynopsis.cpp. Revisit if a cleaner inline trigger is found. */
#pragma auto_inline on
UnkMotionSubImpl_8034FBFC::~UnkMotionSubImpl_8034FBFC() {
    RemoveFromWorlds();
    for (int i = 0; i < 3; i++) {
        if (m_clumps[i] != 0) {
            fn_80457468(m_clumps[i]);
            m_clumps[i] = 0;
        }
    }
}
#pragma auto_inline reset

void UnkMotionSubImpl_8034FBFC::PlaceModels() {
    for (int i = 0; i < 3; i++) {
        if (m_clumps[i] != 0) {
            UnkMotionRecord_800AAB74 *node = m_nodes[i];
            RwFrame *frame = static_cast<RwFrame *>(m_clumps[i]->object.parent);
            frame->modelling = fn_800591F0(*node->field_0x0);
            fn_8048722C(frame);
        }
    }
}

void UnkMotionSubImpl_8034FBFC::CollectModels(std::vector<void *> &objects) {
    for (int i = 0; i < 3; i++) {
        if (m_clumps[i] != 0) {
            objects.push_back(m_clumps[i]);
        }
    }
}

void UnkMotionSubImpl_8034FBFC::AddToWorlds() {
    UnkManager_8003A840 *manager = UnkManager_8003A840::Instance();
    for (int i = 0; i < 3; i++) {
        if (m_clumps[i] != 0) {
            RpWorld *world = manager->GetWorld(fn_80169350(fn_80169364(m_clumps[i])));
            if (world != 0) {
                SetClumpWorld(world, m_clumps[i]);
            }
        }
    }
}

} // namespace Shadow
} // namespace Player

Player::Shadow::MotionSub *fn_8034F890(Task *parent,
                                       const boost::shared_ptr<Player::PlayerBase> &owner) {
    int variant = -1;
    switch (owner->GetCharacter()) {
    case CHARACTER_2P_GUN_PINK:
        variant = 0;
        break;
    case CHARACTER_2P_GUN_BLUE:
        variant = 1;
        break;
    case CHARACTER_2P_CANNON_ORANGE:
        variant = 2;
        break;
    case CHARACTER_2P_CANNON_GREEN:
        variant = 3;
        break;
    }
    if (variant >= 0) {
        return new Player::Shadow::MotionSub(parent, owner, variant);
    }
    return 0;
}

namespace Player {
namespace Shadow {

MotionSub::MotionSub(Task *parent, const boost::shared_ptr<PlayerBase> &owner, int variant)
    : Task(parent), m_impl(new UnkMotionSubImpl_8034FBFC(owner, variant)) {}

MotionSub::~MotionSub() {}

void MotionSub::Update(float dt) {
    m_impl->PlaceModels();
}

void MotionSub::fn_8034F728() {}

void MotionSub::fn_8034F704(std::vector<void *> &objects) {
    m_impl->CollectModels(objects);
}

void MotionSub::fn_8034F6E0() {
    m_impl->AddToWorlds();
}

void MotionSub::fn_8034F66C() {
    m_impl->RemoveFromWorlds();
}

} // namespace Shadow
} // namespace Player
