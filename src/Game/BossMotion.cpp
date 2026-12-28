/* BossMotion (class name from RTTI): a task that BossCtrl's object creates for a boss, with its
 * object UnkBossMotionImpl_8017A66C (placeholder name). File name inferred from the class. Method
 * and member names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/BossMotion.h"
#include "Game/BossVarParam.h"
#include "Game/GameState.h"
#include "Game/ResourceManager.h"
#include "Game/MotionBinding.h"
#include "Game/MotionControl.h"
#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"

/* The boss's motion. The constructor creates it from the bone id that the boss resource gives for
 * the table's boneIndex, stores it in the variables' m_motion and stores in their m_motionIdBase
 * the resource's value for the table's motionIndex less the table's firstMotionNumber. Update
 * creates the motion binding once it has the motion and the variables have a clump, passes the
 * character info's position and rotation to the motion, sets the frame speed and the blend speed of
 * each of its players to g_gameState.frameTime.character.scale, updates the motion
 * (stMtnUpdatePlayWork), copies its position back to the character info and passes the variables'
 * m_modelOffset to the motion binding (behaviour inferred). */
class UnkBossMotionImpl_8017A66C {
  public:
    UnkBossMotionImpl_8017A66C(BossVarParam *param);
    /* Inline: checked_delete expands it (0x8017A430). */
    ~UnkBossMotionImpl_8017A66C() {
        if (m_motion != 0) {
            stMtnDestroyPlayWork(m_motion);
            m_motion = 0;
            m_param->m_motion = 0;
        }
        if (m_motionBinding != 0) {
            delete m_motionBinding;
            m_motionBinding = 0;
        }
    }
    void Update(float arg);

    /* 0x0 */ _stMtnPlayWork *m_motion;
    /* Created by an Update that has the motion and the variables' clump while this is still null
     * (a failed allocation leaves it null, and the next Update tries again). */
    /* 0x4 */ MotionBinding *m_motionBinding;
    /* 0x8 */ BossVarParam *m_param;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is unrecovered:
     * the destructor releases the motion (stMtnDestroyPlayWork) and deletes the motion binding, so
     * a memberwise copy would release both twice. Declared and not defined. */
    UnkBossMotionImpl_8017A66C(const UnkBossMotionImpl_8017A66C &);
    UnkBossMotionImpl_8017A66C &operator=(const UnkBossMotionImpl_8017A66C &);
};
CHECK_SIZEOF(UnkBossMotionImpl_8017A66C, 0xC);

/* The boss's resource is registered under key RESOURCE_BOSS (for example by HeavyDog0410's
 * descriptor hook). */
UnkBossMotionImpl_8017A66C::UnkBossMotionImpl_8017A66C(BossVarParam *param)
    : m_motionBinding(0), m_param(param) {
    unsigned int boneId =
        ResourceManager::Instance()->GetBoneId(RESOURCE_BOSS, m_param->m_paramTable->boneIndex);

    m_param->m_motionIdBase =
        ResourceManager::Instance()->GetMotionId(RESOURCE_BOSS, m_param->m_paramTable->motionIndex);
    m_param->m_motionIdBase -= m_param->m_paramTable->firstMotionNumber;
    m_motion = stMtnCreatePlayWork(boneId, m_param->m_paramTable->playerCount);
    m_param->m_motion = m_motion;
}

void UnkBossMotionImpl_8017A66C::Update(float arg) {
    if (m_motionBinding == 0 && m_motion != 0 && m_param->m_clump != 0) {
        m_motionBinding = new MotionBinding(m_param->m_clump, m_motion);
    }

    Vector3 position;
    Vector3 rotation;
    position.x = m_param->m_charInfo->m_position.x;
    position.y = m_param->m_charInfo->m_position.y;
    position.z = m_param->m_charInfo->m_position.z;
    rotation.x = m_param->m_charInfo->m_rotation.x;
    rotation.y = m_param->m_charInfo->m_rotation.y;
    rotation.z = m_param->m_charInfo->m_rotation.z;
    stMtnSetPositionAndRotation(m_motion, &position, &rotation, 0);
    for (int i = 0; i < stMtnGetPlayerCount(m_motion); i++) {
        stMtnRequestFrameSpeed(m_motion, i, g_gameState.frameTime.character.scale);
        stMtnRequestBlendSpeed(m_motion, i, g_gameState.frameTime.character.scale);
    }
    stMtnUpdatePlayWork(m_motion);

    Vector3 motionPosition;
    stMtnGetPosition(m_motion, &motionPosition);
    m_param->m_charInfo->m_position.x = motionPosition.x;
    m_param->m_charInfo->m_position.y = motionPosition.y;
    m_param->m_charInfo->m_position.z = motionPosition.z;
    if (m_motionBinding != 0) {
        m_motionBinding->Update(&m_param->m_modelOffset);
    }
}

BossMotion::BossMotion(Task *parent, BossVarParam *param)
    : Task(parent), m_impl(new UnkBossMotionImpl_8017A66C(param)) {
    m_name = "Motion";
}

BossMotion::~BossMotion() {}

void BossMotion::Update(float dt) {
    m_impl->Update(g_gameState.frameTime.character.time);
}
