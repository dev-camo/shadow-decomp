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

/* Each display event in the ordinary enemies' motion files carries two words.
 * The handlers read only the first. The second is always zero in these files.
 * The names are inferred from the clips and the handlers. Only the handlers
 * identify IDs 0 and 13 in these enemies. */
struct EnemyDisplayEvent {
    enum Id {
        GUN_SOLDIER_STUMBLE = 0,
        GUN_SOLDIER_FOOTSTEP = 1,
        GUN_SOLDIER_LANDING = 2,
        BK_FOOTSTEP = 3,
        BK_LANDING = 4,
        BK_WORM_APPEAR = 5,
        BK_WING_SMALL_FLAP = 6,
        BK_SWORD_SWISH = 7,
        BK_WING_LARGE_AIR_CUTTER = 8,
        BK_WORM_SHOOT = 9,
        BK_WORM_MOVE = 10,
        EGG_FOOTSTEP = 11,
        EGG_LANDING = 12,
        GUN_ROBOT_FOOTSTEP = 13,
        GUN_ROBOT_LANDING = 14,
        BK_WING_LARGE_FLAP = 15,
        GUN_BIGFOOT_STARTUP = 16,
        GUN_BIGFOOT_FOOTSTEP = 17,
        GUN_BIGFOOT_LANDING = 18,
        BK_WORM_CHARGE = 19,
        BK_WORM_LOCKON = 20,
        BK_GIANT_LANDING = 21,
        BK_GIANT_FOOTSTEP = 22,
        BK_GIANT_BRANDISH = 23,
        BK_GIANT_DROP = 24,
        GUN_ROBOT_DASH = 25,
        GUN_BIGFOOT_HOVER = 26,
        BK_NINJA_LANDING = 27,
        BK_CHAOS_ATTACK = 28,
        EGG_PAWN_DASH = 34,
        EGG_PAWN_SPEAR = 35
    };

    /* 0x00 */ int id;
};
CHECK_SIZEOF(EnemyDisplayEvent, 0x4);

/* EnemyDispFunc is the original RTTI name. The vptr at 0x0C follows the vector.
 * EnemyDispCommon binds OnMotionEvent to the model's EnemyMotion (USA (GUPE8P)
 * 0x801A1798 to 0x801A1814). The parameter lists for slots 0x40 through 0x58 are
 * inferred from the callers and overrides.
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
    /* The North American Xbox release takes the position by address and the rotation
     * by value (0xC5ED0). The const reference is inferred. */
    virtual void SetDisplayPose(const Vector3 &position, Angle3 rotation) {} // 0x38
    virtual void SetRootMotionEnabled(bool enabled) {}                       // 0x3C
    /* EnemyDispCommon passes display cues to OnDisplayEvent and ignores its return
     * value. EggPawn returns false even after it handles the dash and spear. */
    virtual void OnMotionEvent(EnemyMotionEventArg &event) {} // 0x40
    virtual bool OnDisplayEvent(EnemyDisplayEvent *event) {   // 0x44
        return false;
    }
    // EnemyStatusCommon::fn_801A8020 passes the point and direction at offsets 0x18 and 0x34
    // in AttackCallbackParam. EnemyDispCommon passes the direction to GetAngleXY.
    virtual void PlayDamageEffect(const Vector3 &position, const Vector3 &direction) {} // 0x48
    virtual void PlayDeathEffect() {}                                                   // 0x4C
    virtual void PlayAppearEffect() {}                                                  // 0x50
    virtual void PlayWarpEffect() {}                                                    // 0x54
    // EnemyDispCommon stores a byte in its overrides of slots 0x3C and 0x58 (bool inferred).
    virtual void SetMissionTargetVisible(bool visible) {} // 0x58
};
CHECK_SIZEOF(EnemyDispFunc, 0x10);

#endif
