#ifndef GAME_ENEMY_ENEMYRENDER_H
#define GAME_ENEMY_ENEMYRENDER_H

#include "Game/Enemy/EnemyMotionEventArg.h"
#include "Game/Math/Geometry.h"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class EnemyModel;
struct EnemyModelDesc;
class EnemyMotion;
struct _stMtnPlayWork;

/* Enemy model and motion wrapper (class name EnemyRender and inner EnemyRender::Impl from RTTI in
 * EnemyRender.cpp). Owners hold it through the boost::shared_ptr returned by
 * EnemyRender::Create; the constructor and destructor are defined in EnemyRender.cpp, where
 * boost::checked_delete<EnemyRender> is instantiated.
 *
 * Member function and member names are inferred from their bodies and callers (EggLastMech,
 * BkWingLargeAI, EnemyBaseAI, EnemyDispCommon). */
class EnemyRender {
  public:
    class Impl;

    EnemyRender();
    ~EnemyRender();

    /* Creates an EnemyRender from resource key and parts without motion control (name inferred). */
    static boost::shared_ptr<EnemyRender> Create(int key, const EnemyModelDesc &parts);
    /* Creates an EnemyRender from resource key, parts and motion ids (name inferred). */
    static boost::shared_ptr<EnemyRender> Create(int key, const EnemyModelDesc &parts,
                                                 unsigned int boneId, unsigned int firstMotionId);

    /* Stores value in Impl::m_speedScale (0x38). */
    void SetSpeedScale(float value);
    /* Clears Impl::m_motion.m_callback. */
    void ClearMotionEventCallback();
    /* Installs the callback of the model's motion events. */
    void SetMotionEventCallback(const boost::function1<void, EnemyMotionEventArg &> &callback);
    /* Returns Impl::m_motion.m_control. */
    _stMtnPlayWork *GetPlayWork();
    /* Returns the model's position from EnemyMotion::GetPosition (stMtnGetPosition). */
    Vector3 GetPosition();
    /* Returns the motion movement vector from EnemyMotion::GetMovement (stMtnGetMovement). */
    Vector3 GetMovement();
    /* Returns the translation of node nodeId, or g_zeroVector when GetNodeMatrix returns null. */
    Vector3 GetNodePosition(int nodeId);
    /* Returns the node's matrix from the motion object, or null if the node is missing. */
    Matrix34 *GetNodeMatrix(int nodeId);
    EnemyMotion *GetMotion();
    EnemyModel *GetModel();
    /* Hides all model parts via EnemyModel::Hide. Declared const from scheduling alone:
     * the original loads m_impl before saving the link register (USA 0x802CD5D4), which MWCC does
     * here only for a const method. */
    void Hide() const;
    /* Shows all model parts via EnemyModel::Show. Declared const from scheduling alone
     * (USA 0x802CD5F8), as for Hide. */
    void Show() const;
    /* Returns Impl::m_alpha (0x34). */
    float GetAlpha();
    /* Stores alpha in Impl::m_alpha (0x34). */
    void SetAlpha(float alpha);
    /* EnemyMotion::Translate takes the difference from the current position. */
    void SetPosition(const Vector3 &position);
    /* Uses ST_MTN_BLEND_TYPE_TRANS for a positive blend duration. */
    void PlayMotion(unsigned short motionId, float blendFrames);
    void SetRotation(const Angle3 &rotation);
    void SetMatrix(const Matrix34 &matrix);
    void SetPose(const Vector3 &position, const Angle3 &rotation);
    /* Places the model via EnemyModel::SetPose(position, rotation). */
    void SetModelPose(const Vector3 &position, const Angle3 &rotation);
    /* Applies m_alpha and updates part frames with transform via EnemyModel::UpdateFrames. */
    void UpdateModel(const Matrix34 *transform);
    /* Applies m_alpha and updates part frames via EnemyModel::UpdateFrames. */
    void UpdateModel();
    /* Advances the model's motion (dt is passed to Impl::UpdateMotion, which uses
     * g_gameState.frameTime.character.scale * m_speedScale). */
    void UpdateMotion(float dt);
    /* Initializes the model without motion control. */
    void Init(int key, const EnemyModelDesc &parts);
    /* Initializes the model and, when boneId is non-zero, its motion control. */
    void Init(int key, const EnemyModelDesc &parts, unsigned int boneId,
              unsigned int firstMotionId);

    /* 0x00 */ boost::shared_ptr<Impl> m_impl;

  private:
    EnemyRender(const EnemyRender &);
    EnemyRender &operator=(const EnemyRender &);
};
CHECK_SIZEOF(EnemyRender, 0x8);

#endif
