#ifndef GAME_ENEMY_DISP_FUNC_H
#define GAME_ENEMY_DISP_FUNC_H

#include "Game/EnemyMotionEventArg.h"
#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class EnemyModel;
class EnemyMotion;
/* Enemy model wrapper (class name from RTTI); its 8-byte view and members (including
 * EnemyRender::Create) are in Game/EnemyRender.h. */
class EnemyRender;

/* Argument of slot 0x44 (placeholder name); its implementations switch on the word at 0x0. */
struct UnkEnemyDispEvent_8019B40C {
    /* 0x00 */ int field_0x0;
};
CHECK_SIZEOF(UnkEnemyDispEvent_8019B40C, 0x4);

/* EnemyDispFunc is the original RTTI name. The vptr at 0x0C follows the vector.
 * EnemyDispCommon binds slot 0x40 to receive motion events from the model's EnemyMotion
 * (USA (GUPE8P) 0x801A1798 to 0x801A1814). The parameter lists for slots 0x40 through 0x58
 * are inferred from the callers and overrides.
 *
 * The vtable at 0x8053A480 uses seven defaults from files linked before Enemy.cpp. EggPawn
 * supplies slot 0x1C, BkWingLargeAI 0x20 and 0x50, GunBeetle 0x24, SoldierCommonAI 0x30,
 * BkSoldierAI 0x3C and BkWormAI 0x4C. The other 14 follow the initializer in Enemy.cpp. */
class EnemyDispFunc {
  public:
    /* The default position and movement queries share this vector. */
    /* 0x00 */ Vector3 m_defaultVector;

    /* TEnemySetBase calls UpdateMotion before movement and UpdateDisplay after it.
     * The display method and field names are inferred. */
    virtual void SetupDisplay() {}          // 0x08
    virtual void UpdateMotion(float dt) {}  // 0x0C
    virtual void UpdateDisplay(float dt) {} // 0x10

    /* MotionBinding applies this transform after animation. BkNinja supplies it
     * while disappearing and reappearing. The names of these queries are inferred. */
    virtual const Matrix34 *GetExtraTransform() { // 0x14
        return 0;
    }
    virtual EnemyModel *GetModel() { // 0x18
        return 0;
    }
    virtual EnemyMotion *GetMotion() { // 0x1C
        return 0;
    }
    virtual boost::shared_ptr<EnemyRender> GetRender() { // 0x20
        return boost::shared_ptr<EnemyRender>();
    }
    virtual Matrix34 *GetNodeMatrix(unsigned int) { // 0x24
        return 0;
    }

    virtual Vector3 GetRootMotionDelta() { // 0x28
        return m_defaultVector;
    }
    virtual Vector3 GetModelPosition() { // 0x2C
        return m_defaultVector;
    }
    virtual void SetRootMotionScale(float scale) {} // 0x30
    virtual float GetRootMotionScale() {            // 0x34
        return 1.0f;
    }
    // The callers copy the rotation and pass the position by address (signature inferred).
    virtual void SetDisplayPose(const Vector3 &position, Angle3 rotation) {} // 0x38
    virtual void SetRootMotionEnabled(bool enabled) {}                       // 0x3C
    virtual void fn_8019B408(EnemyMotionEventArg &event) {}                  // 0x40
    virtual bool fn_8019B40C(UnkEnemyDispEvent_8019B40C *event) {            // 0x44
        return false;
    }
    // EnemyStatusCommon::fn_801A8020 passes the point and direction at offsets 0x18 and 0x34
    // in AttackCallbackParam. EnemyDispCommon passes the direction to GetAngleXY.
    virtual void fn_8019B414(const Vector3 &position, const Vector3 &direction) {} // 0x48
    virtual void fn_801834D4() {}                                                  // 0x4C
    virtual void fn_801812C8() {}                                                  // 0x50
    virtual void fn_8019B418() {}                                                  // 0x54
    // EnemyDispCommon stores a byte in its overrides of slots 0x3C and 0x58 (bool inferred).
    virtual void SetMissionTargetVisible(bool visible) {} // 0x58
};
CHECK_SIZEOF(EnemyDispFunc, 0x10);

#endif
