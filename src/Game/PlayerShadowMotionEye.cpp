/* Player::Shadow::MotionEye (class name and Task base from RTTI): the models of Shadow's eyes and
 * eyelids. File name inferred from the class. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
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

/* The eyelids of MotionEye, 0x2C bytes (name inferred). Each of their frames is a model of its own,
 * and all of them stay in their RenderWare worlds; only the current one is shown. */
class MotionEyelid {
  public:
    enum Mode {
        MODE_BLINK, /* closes the eyes for a moment every two seconds */
        MODE_FIXED  /* keeps the frame; nothing sets this mode */
    };

    MotionEyelid(const boost::shared_ptr<PlayerBase> &owner, PlayerMotionNode *headNode,
                 MaterialParam *parameters, const MotionResources &resources);
    ~MotionEyelid() {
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
    void CollectClumps(std::vector<void *> &objects);
    void UpdateBlink(float dt);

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

    /* 0x00 */ PlayerMotionNode *m_headNode;
    /* 0x04 */ RpClump *m_clumps[MotionResources::EYELID_FRAME_MAX];
    /* 0x18 */ Mode m_mode;
    /* 0x1C */ int m_phase; /* of the blinking */
    /* 0x20 */ float m_timer;
    /* 0x24 */ int m_frame;
    /* 0x28 */ bool m_hidden;
};
CHECK_SIZEOF(MotionEyelid, 0x2C);

/* See PlayerShadowMotionEye.h, which describes what the functions of MotionEye do with these
 * members (names inferred). */
class MotionEyeImpl {
  public:
    MotionEyeImpl(const boost::shared_ptr<PlayerBase> &owner, const MotionResources &resources);
    ~MotionEyeImpl();

    void Update();
    void CollectClumps(std::vector<void *> &objects);
    void Show();
    void Hide();
    void LoadResources();
    void ReleaseClumps();

    int GetEyelidFrame() const {
        return m_eyelid->m_frame;
    }

  private:
    /* 0x00 */ MotionEyelid *m_eyelid;
    /* 0x04 */ boost::shared_ptr<PlayerBase> m_owner;
    /* 0x0C */ PlayerMotionNode *m_headNode;
    /* 0x10 */ RpClump *m_eyeClumps[MotionResources::EYE_MAX];
    /* 0x18 */ MotionResources m_resources;
};
CHECK_SIZEOF(MotionEyeImpl, 0x90);

MotionEyelid::MotionEyelid(const boost::shared_ptr<PlayerBase> &owner, PlayerMotionNode *headNode,
                           MaterialParam *parameters, const MotionResources &resources)
    : m_mode(MODE_BLINK), m_phase(0), m_timer(0.0f), m_frame(0), m_hidden(false) {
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

void MotionEyelid::Update(float dt) {
    switch (m_mode) {
    case MODE_BLINK:
        UpdateBlink(dt);
        break;
    case MODE_FIXED:
        break;
    }
    if (m_clumps[m_frame] != 0) {
        RwFrame *frame = static_cast<RwFrame *>(m_clumps[m_frame]->object.parent);
        frame->modelling = ToRwMatrix(*m_headNode->matrix);
        RwFrameUpdateObjects(frame);
    }
}

void MotionEyelid::CollectClumps(std::vector<void *> &objects) {
    void *clump = m_clumps[m_frame];
    if (clump != 0) {
        objects.push_back(clump);
    }
}

void MotionEyelid::UpdateBlink(float dt) {
    int nextFrame = m_frame;
    if (!m_hidden) {
        m_timer += dt;
        switch (m_phase) {
        case 0: /* open */
            if (m_timer >= 2.0f) {
                m_timer -= 2.0f;
                m_phase++;
            }
            break;
        case 1: /* closes */
            if (m_timer >= 0.025f) {
                m_timer -= 0.025f;
                nextFrame++;
                if (nextFrame >= MotionResources::EYELID_FRAME_MAX) {
                    nextFrame = MotionResources::EYELID_FRAME_MAX - 1;
                    m_phase++;
                }
            }
            break;
        case 2: /* opens again */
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
}

MotionEyeImpl::MotionEyeImpl(const boost::shared_ptr<PlayerBase> &owner,
                             const MotionResources &resources)
    : m_eyelid(0), m_owner(owner), m_resources(resources) {
    if (m_owner->m_motion != 0) {
        PlayerMotion *motion = m_owner->m_motion;
        m_eyelid = new MotionEyelid(m_owner, motion->GetNode(PlayerMotion::NODE_HEAD),
                                    motion->GetMaterialParam(), m_resources);
    }
    m_eyeClumps[0] = 0;
    m_eyeClumps[1] = 0;
    LoadResources();
}

MotionEyeImpl::~MotionEyeImpl() {
    ReleaseClumps();
    delete m_eyelid;
}

void MotionEyeImpl::Update() {
    for (int i = 0; i < MotionResources::EYE_MAX; i++) {
        if (m_eyeClumps[i] != 0) {
            RwFrame *frame = static_cast<RwFrame *>(m_eyeClumps[i]->object.parent);
            frame->modelling = ToRwMatrix(*m_headNode->matrix);
            RwFrameUpdateObjects(frame);
        }
    }
    m_eyelid->Update(m_owner->GetFrameTime()->time);
}

void MotionEyeImpl::CollectClumps(std::vector<void *> &objects) {
    objects.push_back(m_eyeClumps[0]);
    objects.push_back(m_eyeClumps[1]);
    m_eyelid->CollectClumps(objects);
}

void MotionEyeImpl::Show() {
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
    m_eyelid->Show();
}

void MotionEyeImpl::Hide() {
    for (int i = 0; i < MotionResources::EYE_MAX; i++) {
        if (m_eyeClumps[i] != 0) {
            RpWorld *world = RpClumpGetWorld(m_eyeClumps[i]);
            if (world != 0) {
                RpWorldRemoveClump(world, m_eyeClumps[i]);
            }
        }
    }
    m_eyelid->Hide();
}

void MotionEyeImpl::LoadResources() {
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

void MotionEyeImpl::ReleaseClumps() {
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
    : Task(parent), m_impl(new MotionEyeImpl(owner, resources)) {
    m_name = "MotionEye";
}

MotionEye::~MotionEye() {}

void MotionEye::Update(float) {
    m_impl->Update();
}

void MotionEye::UpdateModels() {}

void MotionEye::CollectClumps(std::vector<void *> &objects) {
    m_impl->CollectClumps(objects);
}

void MotionEye::Show() {
    m_impl->Show();
}

void MotionEye::Hide() {
    m_impl->Hide();
}

int MotionEye::GetEyelidFrame() {
    return m_impl->GetEyelidFrame();
}

} // namespace Shadow
} // namespace Player
