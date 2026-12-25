/* BossMotion (class name from RTTI): a task that BossCtrl's object creates for a boss, with its
 * object UnkBossMotionImpl_8017A66C (placeholder name). File name inferred from the class. Method
 * and member names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/BossMotion.h"
#include "Game/BossVarParam.h"
#include "Game/GameState.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_80015A7C.h"
#include "Game/MotionControl.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"

/* The boss's motion. The constructor creates it from the bone id that the boss resource gives for
 * the table's field_0x4, stores it in the variables' field_0x3C and stores in their field_0x44 the
 * resource's value for the table's field_0x8 less the table's field_0xC. Update creates the
 * Unk80015A7C object once it has the motion and the variables have a clump, passes the character
 * info's position and rotation to the motion, sets the frame speed and the blend speed of each of
 * its players to g_gameState.frameTime.characterTimeScale, updates the motion
 * (stMtnUpdatePlayWork), copies its position back to the character info and passes the variables'
 * field_0x48 to the Unk80015A7C object (behaviour inferred). */
class UnkBossMotionImpl_8017A66C {
  public:
    UnkBossMotionImpl_8017A66C(BossVarParam *param);
    /* Inline: checked_delete expands it (0x8017A430). */
    ~UnkBossMotionImpl_8017A66C() {
        if (m_motion != 0) {
            stMtnDestroyPlayWork(m_motion);
            m_motion = 0;
            m_param->field_0x3C = 0;
        }
        if (field_0x4 != 0) {
            delete field_0x4;
            field_0x4 = 0;
        }
    }
    void Update(float arg);

    /* 0x0 */ _stMtnPlayWork *m_motion;
    /* Created by an Update that has the motion and the variables' clump while this is still null
     * (a failed allocation leaves it null, and the next Update tries again). */
    /* 0x4 */ Unk80015A7C *field_0x4;
    /* 0x8 */ BossVarParam *m_param;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is unrecovered:
     * the destructor releases the motion (stMtnDestroyPlayWork) and deletes the object at 0x4, so a
     * memberwise copy would release both twice. Declared and not defined. */
    UnkBossMotionImpl_8017A66C(const UnkBossMotionImpl_8017A66C &);
    UnkBossMotionImpl_8017A66C &operator=(const UnkBossMotionImpl_8017A66C &);
};
CHECK_SIZEOF(UnkBossMotionImpl_8017A66C, 0xC);

/* The boss's resource is registered under key 0x16 (for example by HeavyDog0410's descriptor
 * hook). */
UnkBossMotionImpl_8017A66C::UnkBossMotionImpl_8017A66C(BossVarParam *param)
    : field_0x4(0), m_param(param) {
    unsigned int boneId = UnkResourceManager_800122D4::Instance()->GetBoneId(
        RESOURCE_BOSS, m_param->field_0x4->field_0x4);

    m_param->field_0x44 = UnkResourceManager_800122D4::Instance()->GetMotionId(
        RESOURCE_BOSS, m_param->field_0x4->field_0x8);
    m_param->field_0x44 -= m_param->field_0x4->field_0xC;
    m_motion = stMtnCreatePlayWork(boneId, m_param->field_0x4->field_0x10);
    m_param->field_0x3C = m_motion;
}

void UnkBossMotionImpl_8017A66C::Update(float arg) {
    if (field_0x4 == 0 && m_motion != 0 && m_param->field_0x2C != 0) {
        field_0x4 = new Unk80015A7C(m_param->field_0x2C, m_motion);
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
        stMtnRequestFrameSpeed(m_motion, i, g_gameState.frameTime.characterTimeScale);
        stMtnRequestBlendSpeed(m_motion, i, g_gameState.frameTime.characterTimeScale);
    }
    stMtnUpdatePlayWork(m_motion);

    Vector3 motionPosition;
    stMtnGetPosition(m_motion, &motionPosition);
    m_param->m_charInfo->m_position.x = motionPosition.x;
    m_param->m_charInfo->m_position.y = motionPosition.y;
    m_param->m_charInfo->m_position.z = motionPosition.z;
    if (field_0x4 != 0) {
        field_0x4->fn_80015980(&m_param->field_0x48);
    }
}

BossMotion::BossMotion(Task *parent, BossVarParam *param)
    : Task(parent), m_impl(new UnkBossMotionImpl_8017A66C(param)) {
    m_name = "Motion";
}

BossMotion::~BossMotion() {}

void BossMotion::Update(float dt) {
    m_impl->Update(g_gameState.frameTime.characterFrameTime);
}
