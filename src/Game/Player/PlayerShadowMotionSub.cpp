/* Player::Shadow::MotionSub (USA (GUPE8P) 0x8034F66C-0x8034FD04). File named after the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first); the state's functions come first and are emitted after the task's. */
#include "Game/Player/PlayerShadowMotionSub.h"
#include "Game/Common/CharacterFile.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/System/SetClumpWorld.h"
#include "Game/Math/ToRwMatrix.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/System/ClumpUtility.h"
#include "Game/System/LandManager.h"
#include "Game/Gadget/ClumpAttribute.h"
#include "rw/rpworld.h"

namespace Player {
namespace Shadow {

/* One model of a variant: the owner's node that it follows (NODE_MAX for no model) and the resource
 * to clone (struct and table names inferred). */
struct MotionSubModel {
    /* 0x0 */ PlayerMotion::Node node;
    /* 0x4 */ int resource;
};

/* The three models of each of the four variants CreateMotionSub selects: the glare of the eyes and
 * the lights of the gun, which only the robots of the 2-player mode have. */
static const MotionSubModel s_variantModels[4][3] = {
    {{PlayerMotion::NODE_HEAD, Shadow2PGunPinkFile::SWMTLPEYEGLARE_DFF},
     {PlayerMotion::NODE_LEFT_HAND, Shadow2PGunPinkFile::SWMTLPGUNGLARE_DFF},
     {PlayerMotion::NODE_LEFT_HAND, Shadow2PGunPinkFile::SWMTLPGUNLIGHT_DFF}},
    {{PlayerMotion::NODE_HEAD, Shadow2PGunBlueFile::SWMTLBEYEGLARE_DFF},
     {PlayerMotion::NODE_LEFT_HAND, Shadow2PGunBlueFile::SWMTLBGUNGLARE_DFF},
     {PlayerMotion::NODE_LEFT_HAND, Shadow2PGunBlueFile::SWMTLBGUNLIGHT_DFF}},
    {{PlayerMotion::NODE_HEAD, Shadow2PCannonOrangeFile::SWCNNOEYEGLARE_DFF},
     {PlayerMotion::NODE_LEFT_HAND, Shadow2PCannonOrangeFile::SWCNNOGUNLIGHT_DFF},
     {PlayerMotion::NODE_MAX, -1}},
    {{PlayerMotion::NODE_HEAD, Shadow2PCannonGreenFile::SWCNNGEYEGLARE_DFF},
     {PlayerMotion::NODE_LEFT_HAND, Shadow2PCannonGreenFile::SWCNNGGUNLIGHT_DFF},
     {PlayerMotion::NODE_MAX, -1}},
};

class MotionSub::Impl {
  public:
    Impl(const boost::shared_ptr<PlayerBase> &owner, int variant);
    ~Impl();

    /* Removes the models from their worlds. */
    void RemoveFromWorlds() {
        for (int i = 0; i < 3; i++) {
            if (m_clumps[i]) {
                RpWorld *world = RpClumpGetWorld(m_clumps[i]);
                if (world) {
                    RpWorldRemoveClump(world, m_clumps[i]);
                }
            }
        }
    }
    void PlaceModels();
    void CollectClumps(std::vector<void *> &objects);
    void AddToWorlds();

    /* 0x00 */ boost::shared_ptr<PlayerBase> m_owner;
    /* 0x08 */ PlayerMotionNode *m_nodes[3];
    /* 0x14 */ RpClump *m_clumps[3];
};
CHECK_SIZEOF(MotionSub::Impl, 0x20);

MotionSub::Impl::Impl(const boost::shared_ptr<PlayerBase> &owner, int variant) : m_owner(owner) {
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_owner->GetResourceKey();
    const MotionSubModel *model = s_variantModels[variant];
    for (int i = 0; i < 3; model++, i++) {
        if (model->node < PlayerMotion::NODE_MAX) {
            m_nodes[i] = m_owner->m_motion->GetNode(model->node);
            m_clumps[i] = static_cast<RpClump *>(resources->GetData(key, model->resource));
        } else {
            m_nodes[i] = 0;
            m_clumps[i] = 0;
        }
        if (m_clumps[i]) {
            m_clumps[i] = RpClumpClone(m_clumps[i]);
            SetClumpMaterialParam(m_clumps[i], m_owner->m_motion->GetMaterialParam());
        }
    }
    AddToWorlds();
}

MotionSub::Impl::~Impl() {
    RemoveFromWorlds();
    for (int i = 0; i < 3; i++) {
        if (m_clumps[i]) {
            RpClumpDestroy(m_clumps[i]);
            m_clumps[i] = 0;
        }
    }
}

void MotionSub::Impl::PlaceModels() {
    for (int i = 0; i < 3; i++) {
        if (m_clumps[i]) {
            PlayerMotionNode *node = m_nodes[i];
            RwFrame *frame = static_cast<RwFrame *>(m_clumps[i]->object.parent);
            frame->modelling = ToRwMatrix(*node->matrix);
            RwFrameUpdateObjects(frame);
        }
    }
}

void MotionSub::Impl::CollectClumps(std::vector<void *> &objects) {
    for (int i = 0; i < 3; i++) {
        if (m_clumps[i]) {
            objects.push_back(m_clumps[i]);
        }
    }
}

void MotionSub::Impl::AddToWorlds() {
    LandManager *manager = LandManager::Instance();
    for (int i = 0; i < 3; i++) {
        if (m_clumps[i]) {
            RpWorld *world = manager->GetWorld(GetWorldIndex(GetClumpWorldParm(m_clumps[i])));
            if (world) {
                SetClumpWorld(world, m_clumps[i]);
            }
        }
    }
}

MotionSub *CreateMotionSub(Task *parent, const boost::shared_ptr<PlayerBase> &owner) {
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
        return new MotionSub(parent, owner, variant);
    }
    return 0;
}

MotionSub::MotionSub(Task *parent, const boost::shared_ptr<PlayerBase> &owner, int variant)
    : Task(parent), m_impl(new Impl(owner, variant)) {}

MotionSub::~MotionSub() {}

void MotionSub::Update(float dt) {
    m_impl->PlaceModels();
}

void MotionSub::UpdateModels() {}

void MotionSub::CollectClumps(std::vector<void *> &objects) {
    m_impl->CollectClumps(objects);
}

void MotionSub::Show() {
    m_impl->AddToWorlds();
}

void MotionSub::Hide() {
    m_impl->RemoveFromWorlds();
}

} // namespace Shadow
} // namespace Player
