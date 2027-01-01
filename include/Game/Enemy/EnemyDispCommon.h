#ifndef GAME_ENEMY_ENEMYDISPCOMMON_H
#define GAME_ENEMY_ENEMYDISPCOMMON_H

#include "Game/Enemy/EnemyDispFunc.h"
#include "Game/Enemy/EnemyReferer.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class GiHPGaugeEnemy;
class GiMissionTarget;

/* EnemyDispCommon is the RTTI name. Its vtable replaces all 21 EnemyDispFunc slots and adds
 * QueueShadow (0x5C), the virtual destructor (0x60) and CreateRender (0x64, pure virtual). */
class EnemyDispCommon : public virtual EnemyReferer, public EnemyDispFunc {
  public:
    /* The original (0x801A1CB4) constructs the owning members and stores the flags and floats. */
    EnemyDispCommon();

    // Matching workaround: MWCC emits BkWorm's adjustment thunks in this declaration order
    // (USA 0x801933C4-0x801933F4). Moving QueueShadow and the destructor after the overrides
    // changes that order but keeps the same slot offsets. Revisit if an original declaration
    // turns up.
    virtual void QueueShadow();
    virtual ~EnemyDispCommon();
    virtual void SetupDisplay();
    virtual void UpdateMotion(float dt);
    virtual void UpdateDisplay(float dt);
    // Slots 0x14, 0x20 and 0x58 are defined in the class: the DOL keeps the EggPawn file's copies
    // (0x8017B5A8, 0x8017B5B0 and 0x8017B614, USA), among that file's copies for EggPawn's vtable.
    virtual const Matrix34 *GetExtraTransform() {
        return 0;
    }
    /* GetModel and GetMotion require a live render object. */
    virtual EnemyModel *GetModel();
    virtual EnemyMotion *GetMotion();
    virtual boost::shared_ptr<EnemyRender> GetRender() {
        return m_render;
    }
    virtual Matrix34 *GetNodeMatrix(unsigned int nodeId);
    virtual Vector3 GetRootMotionDelta();
    virtual Vector3 GetModelPosition();
    virtual void SetRootMotionScale(float scale);
    virtual float GetRootMotionScale();
    virtual void SetDisplayPose(const Vector3 &position, Angle3 rotation);
    virtual void SetRootMotionEnabled(bool enabled);
    virtual void OnMotionEvent(EnemyMotionEventArg &event);
    virtual bool OnDisplayEvent(EnemyDisplayEvent *event);
    virtual void PlayDamageEffect(const Vector3 &position, const Vector3 &direction);
    virtual void PlayDeathEffect();
    virtual void PlayAppearEffect();
    virtual void PlayWarpEffect();
    /* The marker follows this request the next time the HP gauge updates. */
    virtual void SetMissionTargetVisible(bool visible) {
        m_showMissionTarget = visible;
    }
    virtual void CreateRender() = 0;

    /* 0x14 */ boost::shared_ptr<EnemyRender> m_render;
    /* 0x1C */ float m_shakeTimer;
    // The constructor sets all three flags. SetRootMotionEnabled writes the second byte
    // (USA 0x801A0B10) and SetMissionTargetVisible the third. The bool types are inferred.
    /* 0x20 */ bool m_modelHidden;
    /* 0x21 */ bool m_rootMotionEnabled;
    /* 0x22 */ bool m_showMissionTarget;
    // SetupDisplay assigns the result of GiHPGaugeEnemy::Create here (USA 0x801A182C-34),
    // destroys the temporary shared_ptr<GiHPGaugeEnemy> (0x801A1840) and disables the gauge
    // through this member (0x801A1854).
    /* 0x24 */ boost::shared_ptr<GiHPGaugeEnemy> m_hpGauge;
    /* 0x2C */ boost::shared_ptr<GiMissionTarget> m_missionTarget;
    /* 0x34 */ float m_shadowWidth;
    /* 0x38 */ float m_shadowRatio;
    /* UpdateDisplay resets the scale to 1 after movement, even without a model. */
    /* 0x3C */ float m_rootMotionScale;

  private:
    /* SetupDisplay and UpdateDisplay use this to update both the gauge and the marker. */
    void UpdateHpGauge();

    // Not copyable (declared only, as in C++03). The callback installed on m_render
    // (USA 0x801A1814) is bound to this instance (0x801A17A4), so a memberwise copy would share
    // the model while its callback still targets the original. The native copy contract is not
    // recovered.
    EnemyDispCommon(const EnemyDispCommon &);
    EnemyDispCommon &operator=(const EnemyDispCommon &);
};
CHECK_OFFSETOF_GC(EnemyDispCommon, m_render, 0x14);
CHECK_OFFSETOF_GC(EnemyDispCommon, m_shakeTimer, 0x1C);
CHECK_OFFSETOF_GC(EnemyDispCommon, m_showMissionTarget, 0x22);
CHECK_OFFSETOF_GC(EnemyDispCommon, m_hpGauge, 0x24);
CHECK_OFFSETOF_GC(EnemyDispCommon, m_missionTarget, 0x2C);
CHECK_OFFSETOF_GC(EnemyDispCommon, m_shadowWidth, 0x34);
CHECK_OFFSETOF_GC(EnemyDispCommon, m_shadowRatio, 0x38);
CHECK_OFFSETOF_GC(EnemyDispCommon, m_rootMotionScale, 0x3C);
CHECK_SIZEOF_GC(EnemyDispCommon, 0x44);

#endif
