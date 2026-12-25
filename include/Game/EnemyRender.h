#ifndef GAME_ENEMY_RENDER_H
#define GAME_ENEMY_RENDER_H

#include "Game/EnemyMotionEventArg.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class Unk801A35AC;
struct Unk801A35ACDescriptor;
class Unk801A4430;
struct _stMtnPlayWork;

/* Enemy model and motion wrapper (class name EnemyRender and inner EnemyRender::Impl from RTTI in
 * Game/EnemyRender.cpp). Owners hold it through the boost::shared_ptr returned by
 * EnemyRender::Create; the constructor and destructor are defined in Game/EnemyRender.cpp, where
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
    static boost::shared_ptr<EnemyRender> Create(int key, const Unk801A35ACDescriptor &parts);
    /* Creates an EnemyRender from resource key, parts and motion ids (name inferred). */
    static boost::shared_ptr<EnemyRender> Create(int key, const Unk801A35ACDescriptor &parts,
                                                 unsigned int boneId, unsigned int firstMotionId);

    /* Stores value in Impl::m_speedScale (0x38). */
    void SetSpeedScale(float value);
    /* Clears Impl::m_motion.m_callback. */
    void ClearMotionEventCallback();
    /* Installs the callback of the model's motion events. */
    void SetMotionEventCallback(const boost::function1<void, EnemyMotionEventArg &> &callback);
    /* Returns Impl::m_motion.m_control. */
    _stMtnPlayWork *GetPlayWork();
    /* Returns the model's position from Unk801A4430::fn_801A46C0 (stMtnGetPosition). */
    Vector3 GetPosition();
    /* Returns the motion movement vector from Unk801A4430::fn_801A469C (stMtnGetMovement). */
    Vector3 GetMovement();
    /* Returns the translation of node nodeId, or lbl_805E07A0 when GetNodeMatrix returns null. */
    Vector3 GetNodePosition(int nodeId);
    /* Returns the matrix of node nodeId from Unk801A4430::fn_801A46E4. */
    Matrix34 *GetNodeMatrix(int nodeId);
    Unk801A4430 *GetMotion();
    Unk801A35AC *GetModel();
    /* Hides all model items via Unk801A35AC::fn_801A3AA0. Declared const from scheduling alone:
     * the original loads m_impl before saving the link register (USA 0x802CD5D4), which MWCC does
     * here only for a const method. */
    void Hide() const;
    /* Shows all model items via Unk801A35AC::fn_801A3AFC. Declared const from scheduling alone
     * (USA 0x802CD5F8), as for Hide. */
    void Show() const;
    /* Returns Impl::m_alpha (0x34). */
    float GetAlpha();
    /* Stores alpha in Impl::m_alpha (0x34). */
    void SetAlpha(float alpha);
    /* Translates the motion to position (computes position - currentPos and passes the delta to
     * Unk801A4430::fn_801A45E0 / stMtnTranslate). */
    void SetPosition(const Vector3 &position);
    /* Calls Unk801A4430::fn_801A4898(motionId, ST_MTN_BLEND_TYPE_TRANS, blendFrames). */
    void PlayMotion(unsigned short motionId, float blendFrames);
    /* Calls Unk801A4430::fn_801A4584(rotation). */
    void SetRotation(const UnkRotation3 &rotation);
    /* Calls Unk801A4430::fn_801A4604(matrix). */
    void SetMatrix(const Matrix34 &matrix);
    /* Places the model via Unk801A4430::fn_801A4640(position, rotation). */
    void SetPose(const Vector3 &position, const UnkRotation3 &rotation);
    /* Places the model via Unk801A35AC::fn_801A367C(position, rotation). */
    void SetModelPose(const Vector3 &position, const UnkRotation3 &rotation);
    /* Applies m_alpha and updates item frames with transform via Unk801A35AC::fn_801A386C. */
    void UpdateModel(const Matrix34 *transform);
    /* Applies m_alpha and updates item frames via Unk801A35AC::fn_801A38E8. */
    void UpdateModel();
    /* Advances the model's motion (dt is passed to Impl::UpdateMotion, which uses
     * g_gameState.frameTime.characterTimeScale * m_speedScale). */
    void UpdateMotion(float dt);
    /* Initializes the model without motion control. */
    void Init(int key, const Unk801A35ACDescriptor &parts);
    /* Initializes the model and, when boneId is non-zero, its motion control. */
    void Init(int key, const Unk801A35ACDescriptor &parts, unsigned int boneId,
              unsigned int firstMotionId);

    /* 0x00 */ boost::shared_ptr<Impl> m_impl;

  private:
    EnemyRender(const EnemyRender &);
    EnemyRender &operator=(const EnemyRender &);
};
CHECK_SIZEOF(EnemyRender, 0x8);

#endif
