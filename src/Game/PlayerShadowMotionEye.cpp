#include "Game/PlayerShadowMotionEye.h"

#include "Game/PlayerBase.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerShadowMotion.h"
#include "Game/SetClumpWorld.h"
#include "Game/ToRwMatrix.h"
#include "Game/ResourceManager.h"
#include "Game/ClumpUtility.h"
#include "Game/MaterialParam.h"
#include "Game/LandManager.h"
#include "Game/ClumpAttribute.h"
#include "Game/fn_8040_vector_types.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"

namespace Player {
namespace Shadow {

/* Eyelid blink animation subobject owned by UnkMotionEyeImpl_800B623C (0x2C bytes; placeholder
 * name, 0x800B6550 constructs it). Loads up to 5 eyelid clumps from resources.eyelids,
 * clones and registers each in its RenderWare world (initially hidden via
 * objRpClumpForAllAtomicsToHide), and cycles frames 0 -> 4 -> 0 every 0.025 s after a 2.0 s open
 * wait when mode is 0 and not hidden. */
class UnkMotionEyeBlink_800B6550 {
  public:
    UnkMotionEyeBlink_800B6550(const boost::shared_ptr<PlayerBase> &owner,
                               PlayerMotionNode *headNode, MaterialParam *parameters,
                               const MotionResources &resources);
    ~UnkMotionEyeBlink_800B6550() {
        for (int i = 0; i < MotionResources::EYELID_FRAME_MAX; i++) {
            if (m_clumps[i] != 0) {
                RpWorld *world = RpClumpGetWorld(m_clumps[i]);
                if (world != 0) {
                    RpWorldRemoveClump(world, m_clumps[i]);
                }
                RpClumpDestroy(m_clumps[i]);
            }
        }
    }

    void Update(float dt);
    void CollectObjects(std::vector<void *> &objects);

    void Hide() {
        if (m_clumps[m_frame] != 0) {
            objRpClumpForAllAtomicsToHide(m_clumps[m_frame]);
        }
        m_hidden = true;
    }

    void Show() {
        if (m_clumps[m_frame] != 0) {
            objRpClumpForAllAtomicsToRender(m_clumps[m_frame]);
        }
        m_hidden = false;
    }

    int GetFrame() const {
        return m_frame;
    }

  public:
    /* 0x00 */ PlayerMotionNode *m_headNode;
    /* 0x04 */ RpClump *m_clumps[MotionResources::EYELID_FRAME_MAX];
    /* 0x18 */ int m_mode;
    /* 0x1C */ int m_phase;
    /* 0x20 */ float m_timer;
    /* 0x24 */ int m_frame;
    /* 0x28 */ bool m_hidden;
};
CHECK_SIZEOF(UnkMotionEyeBlink_800B6550, 0x2C);

/* Private implementation of Player::Shadow::MotionEye (0x90 bytes; placeholder name, 0x800B623C
 * constructs it). Owns up to 2 eye clumps loaded from resources.eyes and the eyelid
 * blink subobject m_blink. */
class UnkMotionEyeImpl_800B623C {
  public:
    UnkMotionEyeImpl_800B623C(const boost::shared_ptr<PlayerBase> &owner,
                              const MotionResources &resources);
    ~UnkMotionEyeImpl_800B623C();

    void Update();
    void CollectObjects(std::vector<void *> &objects);
    void Show();
    void Hide();
    void LoadResources();
    void ReleaseClumps();

    int GetBlinkFrame() const {
        return m_blink->m_frame;
    }

  private:
    /* 0x00 */ UnkMotionEyeBlink_800B6550 *m_blink;
    /* 0x04 */ boost::shared_ptr<PlayerBase> m_owner;
    /* 0x0C */ PlayerMotionNode *m_headNode;
    /* 0x10 */ RpClump *m_eyeClumps[MotionResources::EYE_MAX];
    /* 0x18 */ MotionResources m_resources;
};
CHECK_SIZEOF(UnkMotionEyeImpl_800B623C, 0x90);

UnkMotionEyeBlink_800B6550::UnkMotionEyeBlink_800B6550(const boost::shared_ptr<PlayerBase> &owner,
                                                       PlayerMotionNode *headNode,
                                                       MaterialParam *parameters,
                                                       const MotionResources &resources)
    : m_mode(0), m_phase(0), m_timer(0.0f), m_frame(0), m_hidden(false) {
    (void)owner;
    m_headNode = headNode;
    ResourceManager *manager = ResourceManager::Instance();
    for (int i = 0; i < MotionResources::EYELID_FRAME_MAX; i++) {
        if (resources.eyelids[i].index >= 0) {
            m_clumps[i] = static_cast<RpClump *>(
                manager->GetData(resources.eyelids[i].resourceKey, resources.eyelids[i].index));
        } else {
            m_clumps[i] = 0;
        }
    }
    LandManager *worlds = LandManager::Instance();
    for (int i = 0; i < MotionResources::EYELID_FRAME_MAX; i++) {
        if (m_clumps[i] != 0) {
            m_clumps[i] = RpClumpClone(m_clumps[i]);
            WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clumps[i]));
            RpWorld *world = worlds->GetWorld(index);
            if (world != 0) {
                SetClumpWorld(world, m_clumps[i]);
            }
            objRpClumpForAllAtomicsToHide(m_clumps[i]);
            SetClumpMaterialParam(m_clumps[i], parameters);
        }
    }
}

void UnkMotionEyeBlink_800B6550::Update(float dt) {
    switch (m_mode) {
    case 0: {
        int nextFrame = m_frame;
        if (!m_hidden) {
            m_timer += dt;
            switch (m_phase) {
            case 0:
                if (m_timer >= 2.0f) {
                    m_timer -= 2.0f;
                    m_phase++;
                }
                break;
            case 1:
                if (m_timer >= 0.025f) {
                    m_timer -= 0.025f;
                    nextFrame++;
                    if (nextFrame >= 5) {
                        nextFrame = 4;
                        m_phase++;
                    }
                }
                break;
            case 2:
                if (m_timer >= 0.025f) {
                    m_timer -= 0.025f;
                    nextFrame--;
                    if (nextFrame <= 0) {
                        m_phase = nextFrame = 0;
                    }
                }
                break;
            }
            if (m_frame != nextFrame) {
                if (m_clumps[m_frame] != 0) {
                    objRpClumpForAllAtomicsToHide(m_clumps[m_frame]);
                }
                m_frame = nextFrame;
                if (m_clumps[m_frame] != 0) {
                    objRpClumpForAllAtomicsToRender(m_clumps[m_frame]);
                }
            }
        }
        break;
    }
    case 1:
        break;
    }
    if (m_clumps[m_frame] != 0) {
        RwFrame *frame = static_cast<RwFrame *>(m_clumps[m_frame]->object.parent);
        frame->modelling = ToRwMatrix(*m_headNode->matrix);
        RwFrameUpdateObjects(frame);
    }
}

void UnkMotionEyeBlink_800B6550::CollectObjects(std::vector<void *> &objects) {
    void *clump = m_clumps[m_frame];
    if (clump != 0) {
        objects.push_back(clump);
    }
}

UnkMotionEyeImpl_800B623C::UnkMotionEyeImpl_800B623C(const boost::shared_ptr<PlayerBase> &owner,
                                                     const MotionResources &resources)
    : m_blink(0), m_owner(owner), m_resources(resources) {
    if (m_owner->m_motion != 0) {
        PlayerMotion *motion = m_owner->m_motion;
        m_blink = new UnkMotionEyeBlink_800B6550(m_owner, motion->GetNode(PlayerMotion::NODE_HEAD),
                                                 motion->GetMaterialParam(), m_resources);
    }
    m_eyeClumps[0] = 0;
    m_eyeClumps[1] = 0;
    LoadResources();
}

UnkMotionEyeImpl_800B623C::~UnkMotionEyeImpl_800B623C() {
    ReleaseClumps();
    delete m_blink;
}

void UnkMotionEyeImpl_800B623C::Update() {
    for (int i = 0; i < MotionResources::EYE_MAX; i++) {
        if (m_eyeClumps[i] != 0) {
            RwFrame *frame = static_cast<RwFrame *>(m_eyeClumps[i]->object.parent);
            frame->modelling = ToRwMatrix(*m_headNode->matrix);
            RwFrameUpdateObjects(frame);
        }
    }
    m_blink->Update(*m_owner->field_0x60);
}

void UnkMotionEyeImpl_800B623C::CollectObjects(std::vector<void *> &objects) {
    objects.push_back(m_eyeClumps[0]);
    objects.push_back(m_eyeClumps[1]);
    m_blink->CollectObjects(objects);
}

void UnkMotionEyeImpl_800B623C::Show() {
    LandManager *worlds = LandManager::Instance();
    for (int i = 0; i < MotionResources::EYE_MAX; i++) {
        if (m_eyeClumps[i] != 0) {
            WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_eyeClumps[i]));
            RpWorld *world = worlds->GetWorld(index);
            if (world != 0) {
                SetClumpWorld(world, m_eyeClumps[i]);
            }
        }
    }
    m_blink->Show();
}

void UnkMotionEyeImpl_800B623C::Hide() {
    for (int i = 0; i < MotionResources::EYE_MAX; i++) {
        if (m_eyeClumps[i] != 0) {
            RpWorld *world = RpClumpGetWorld(m_eyeClumps[i]);
            if (world != 0) {
                RpWorldRemoveClump(world, m_eyeClumps[i]);
            }
        }
    }
    m_blink->Hide();
}

void UnkMotionEyeImpl_800B623C::LoadResources() {
    int i;
    if (m_owner->m_motion != 0) {
        PlayerMotion *motion = m_owner->m_motion;
        m_headNode = motion->GetNode(PlayerMotion::NODE_HEAD);
        ResourceManager *manager = ResourceManager::Instance();
        for (i = 0; i < MotionResources::EYE_MAX; i++) {
            if (m_resources.eyes[i].index >= 0) {
                m_eyeClumps[i] = static_cast<RpClump *>(
                    manager->GetData(m_resources.eyes[i].resourceKey, m_resources.eyes[i].index));
            }
        }
        for (i = 0; i < MotionResources::EYE_MAX; i++) {
            if (m_eyeClumps[i] != 0) {
                m_eyeClumps[i] = RpClumpClone(m_eyeClumps[i]);
                SetClumpMaterialParam(m_eyeClumps[i], motion->GetMaterialParam());
            }
        }
    }
    Show();
}

void UnkMotionEyeImpl_800B623C::ReleaseClumps() {
    Hide();
    for (int i = 0; i < MotionResources::EYE_MAX; i++) {
        if (m_eyeClumps[i] != 0) {
            RpClumpDestroy(m_eyeClumps[i]);
            m_eyeClumps[i] = 0;
        }
    }
}

MotionEye::MotionEye(Task *parent, const boost::shared_ptr<PlayerBase> &owner,
                     const MotionResources &resources)
    : Task(parent), m_impl(new UnkMotionEyeImpl_800B623C(owner, resources)) {
    m_name = "MotionEye";
}

MotionEye::~MotionEye() {}

void MotionEye::Update(float dt) {
    (void)dt;
    m_impl->Update();
}

void MotionEye::fn_800B5C30() {}

void MotionEye::fn_800B5C0C(std::vector<void *> &objects) {
    m_impl->CollectObjects(objects);
}

void MotionEye::fn_800B5BE8() {
    m_impl->Show();
}

void MotionEye::fn_800B5BC4() {
    m_impl->Hide();
}

int MotionEye::fn_800B5B90() {
    return m_impl->GetBlinkFrame();
}

} // namespace Shadow
} // namespace Player
