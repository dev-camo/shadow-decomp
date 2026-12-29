/* Player::Npc::NpcMotion (class name from RTTI). File name inferred from the class. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). The helpers for
 * the updates do the same as those of Player::Shadow::ShadowMotion
 * (Game/PlayerShadowMotion.cpp). */
#include "Game/NpcMotion.h"
#include "Game/MetersToUnits.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/SetClumpWorld.h"
#include "Game/ResourceManager.h"
#include "Game/MotionBinding.h"
#include "Game/ClumpUtility.h"
#include "Game/LandManager.h"
#include "Game/ClumpAttribute.h"
#include "Game/MotionControl.h"
#include "Game/MotionUtility.h"

namespace Player {
namespace Npc {

NpcMotion::NpcMotion(Task *parent, const boost::shared_ptr<Npc> &owner)
    : PlayerMotion(parent, owner), m_npcOwner(owner) {}

NpcMotion::~NpcMotion() {}

bool NpcMotion::UpdateVisibility() {
    bool visible = true;
    if (m_npcOwner->IsHidden()) {
        visible = false;
    }
    if (m_npcOwner->m_status.Test(PlayerStatus::InvincibleForTime)) {
        if (++m_blinkCount & 1) {
            visible = false;
        }
    }
    if (visible) {
        Show();
    } else {
        Hide();
    }
    return visible;
}

bool NpcMotion::TrySetup() {
    ResourceManager *manager = ResourceManager::Instance();
    if (manager->GetLoadState(m_npcOwner->GetResourceKey()) == Resource::LOAD_FINISHED) {
        Setup();
        m_npcOwner->m_status.Set(PlayerStatus::Loaded2);
        m_npcOwner->m_status.Set(PlayerStatus::Loaded1);
        State state = m_motionState;
        if (state != STATE_MAX) {
            /* SetMotion does nothing for the state that is set already. */
            m_motionState = STATE_MAX;
            SetMotion(state, 0.0f);
        }
        return true;
    }
    return false;
}

void NpcMotion::SetNodes(const int *nodeIds) {
    if (m_playWork != 0) {
        for (int i = 0; i < NODE_MAX; i++) {
            int id = nodeIds[i];
            bool isBodyNode = true;
            Matrix34 *matrix;
            switch (id) {
            case -1:
                matrix = &m_effectMatrix;
                break;
            case -2:
                matrix = &m_playerMatrix;
                break;
            default: {
                MotionTransform *transform = stMtnGetNodeTransform(m_playWork, id);
                if (transform == 0) {
                    isBodyNode = false;
                }
                /* The matrix is MotionTransform's first member (CHECK_OFFSETOF in its header), so
                 * the pointer converts directly, and a null transform gives a null matrix. */
                matrix = reinterpret_cast<Matrix34 *>(transform);
                break;
            }
            }
            m_nodes[i].matrix = matrix;
            m_nodes[i].isBodyNode = isBodyNode;
        }
    }
}

void NpcMotion::SyncBeforeStep(const Vector3 &offset) {
    ApplyRequestedMotions();
    Vector3 root;
    stMtnGetPosition(m_playWork, &root);
    root = m_npcOwner->m_position + offset - root;
    stMtnTranslate(m_playWork, &root);
    m_playerMatrix.SetIdentity();
    m_playerMatrix *= m_npcOwner->m_smoothNormalMatrix;
    m_playerMatrix.RotateY(m_npcOwner->m_rotation.y);
    m_playerMatrix.RotateX(m_npcOwner->m_rotation.x);
    m_playerMatrix.RotateZ(m_npcOwner->m_rotation.z);
    m_effectMatrix = m_playerMatrix;
    Matrix34 matrix;
    Matrix34ToMotionMatrix(&matrix, &m_playerMatrix);
    stMtnSetRotationMatrix(m_playWork, &matrix);
    Vector3 center;
    center = m_effectMatrix * Vector3(0.0f, MetersToUnits(0.12f), -MetersToUnits(0.16f));
    SetTranslation(&m_effectMatrix, m_npcOwner->m_position + center);
    SetTranslation(&m_playerMatrix, m_npcOwner->m_position);
    m_frameSpeed = CalcFrameSpeed();
    stMtnRequestFrameSpeed(m_playWork, 0, m_frameSpeed);
    if (m_requestedFrame >= 0.0f) {
        stMtnRequestCurrentFrame(m_playWork, 0, m_requestedFrame);
        m_requestedFrame = -1.0f;
    }
}

void NpcMotion::SyncAfterStep(const Vector3 &offset) {
    UpdateBodyNodes();
    Vector3 position;
    stMtnGetPosition(m_playWork, &position);
    m_npcOwner->m_rootMove = position - offset - m_npcOwner->m_position;
    m_npcOwner->m_position = position - offset;
    DispatchMotionEvents();
}

/* Not checked: that the clone was made, and that the world of its WorldParm exists. */
MotionBinding *NpcMotion::CreateModel(const boost::shared_ptr<PlayerBase> &owner,
                                      _stMtnPlayWork *work, int resourceKey, int index) {
    RpClump *clump =
        static_cast<RpClump *>(ResourceManager::Instance()->GetData(resourceKey, index));
    MotionBinding *model = 0;
    if (work != 0 && clump != 0) {
        clump = RpClumpClone(clump);
        model = new MotionBinding(clump, work);
        LandManager *worlds = LandManager::Instance();
        WorldIndex worldIndex = GetWorldIndex(GetClumpWorldParm(clump));
        SetClumpWorld(worlds->GetWorld(worldIndex), clump);
        if (owner->m_motion != 0) {
            SetClumpMaterialParam(clump, owner->m_motion->GetMaterialParam());
        }
    }
    return model;
}

void NpcMotion::DestroyModel(MotionBinding *model) {
    if (model != 0) {
        RpClump *clump = model->GetClump();
        RpWorld *world = RpClumpGetWorld(clump);
        if (world != 0) {
            RpWorldRemoveClump(world, clump);
        }
        delete model;
        RpClumpDestroy(clump);
    }
}

} // namespace Npc
} // namespace Player
