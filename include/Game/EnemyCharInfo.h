#ifndef GAME_ENEMYCHARINFO_H
#define GAME_ENEMYCHARINFO_H

#include "Game/AdjustAngle.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/NearZero.h"
#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"
#include <cmath>

/* Original RTTI name, with CharInfo as its only base: the character info of an enemy
 * (Enemy::m_charInfo). Its constructor (0x801A0280; CreateEnemyCharInfo allocates 0xBC bytes for
 * it) installs the vtable at 0x38 and initialises every member from 0x64 through 0xB8, and its
 * destructor (0x801A0218) releases m_commandUnit at 0x64 (name inferred). */
class EnemyCharInfo : public CharInfo {
  public:
    EnemyCharInfo(Id id);
    virtual ~EnemyCharInfo();
    /* Bind goes straight to the handler. Other commands go through CharCommandManager.
     * Without a command unit, ReceiveCommand deletes the command (USA 0x8019FF24). */
    virtual void ReceiveCommand(CharCommand *command);
    virtual bool CanRecover();

    /* Each call creates a new unit. Commands already queued for this enemy keep a weak
     * pointer to the previous unit (USA 0x8019FD64, name and const reference inferred). */
    void SetCommandHandler(const CharCommandHandler &handler);
    /* Returns a float that depends on CurrentStage::IsCameraDemoActive for g_gameState.currentStage
     * (0x8019FFE0); EggLastMech uses it as its update time (behaviour inferred). */
    float fn_8019FFE0();
    /* Calls the handler immediately if set (USA 0x8019FED0, name inferred). ReceiveCommand
     * checks both pointers and deletes the BindCommand after this call. */
    void DispatchCommand(CharCommand *command);

    /* The two functions below turn the character towards the position target, by at most turnSpeed
     * times fn_8019FFE0's result; a negative turnSpeed stands for field_0xB4. They are inline
     * members: the PS2 release (SLUS-21261) expands them where they are called, fn_8029EB5C in the
     * files of EggShadowAndroid's AI (0x555598) and of EggLastMech's states (0x60DE14, 0x60E240 and
     * 0x60E37C) and fn_8029E488 in the former (0x554EDC). The North American Xbox release has a
     * copy of each (0x110E30 and 0x12D0C0), which gets the character in ecx, as member functions
     * do there.
     * Both copy the difference once more before they use it, in the PS2 release too (its calls of
     * the copy constructor are at 0x554EC8, 0x555578, 0x60DDF4, 0x60E220 and 0x60E35C). The
     * spelling of that copy is inferred. */

    /* Turns m_rotation.y and returns whether it is within 0.0001 of target's direction then
     * (USA (GUPE8P) 0x8029EB5C; behaviour from its body, name a placeholder). */
    bool fn_8029EB5C(const Vector3 &target, float turnSpeed) {
        Vector3 direction = Vector3(target - m_position);
        float yaw = std::atan2(-direction.x, -direction.z);
        float speed = (turnSpeed < 0.0f ? field_0xB4 : turnSpeed) * fn_8019FFE0();
        m_rotation.y = AdjustAngle(yaw, m_rotation.y, speed);
        if (IsNearEqual(yaw, m_rotation.y)) {
            return true;
        }
        return false;
    }
    /* Turns m_rotation.y to the direction's yaw, m_rotation.x to its pitch (ForwardToAngles),
     * limited to field_0xB8 either way, and m_rotation.z to 0. Returns whether the yaw and the
     * pitch are within 0.0001 of these angles then (USA (GUPE8P) 0x8029E488; behaviour from its
     * body, name a placeholder). */
    bool fn_8029E488(const Vector3 &target, float turnSpeed) {
        Vector3 direction = Vector3(target - m_position);
        Angle2 angles = ForwardToAngles(direction);
        float speed = (turnSpeed < 0.0f ? field_0xB4 : turnSpeed) * fn_8019FFE0();
        if (angles.x > field_0xB8) {
            angles.x = field_0xB8;
        } else if (angles.x < -field_0xB8) {
            angles.x = -field_0xB8;
        }
        m_rotation.y = AdjustAngle(angles.y, m_rotation.y, speed);
        m_rotation.x = AdjustAngle(angles.x, m_rotation.x, speed);
        m_rotation.z = AdjustAngle(0.0f, m_rotation.z, speed);
        if (!IsNearEqual(angles.y, m_rotation.y)) {
            return false;
        }
        if (IsNearEqual(angles.x, m_rotation.x)) {
            return true;
        }
        return false;
    }

    /* 0x64 */ boost::shared_ptr<CharCommandUnit> m_commandUnit;
    /* The constructor copies the position here; EggLastMech's update copies it here before it
     * moves (meaning inferred). */
    /* 0x6C */ Vector3 m_previousPosition; // Before this frame's movement (inferred).
    /* The constructor stores 0, 0, -1, 0, 1, 0, 1, 1 and 1 in the nine floats from 0x78. */
    /* 0x78 */ float field_0x78;
    /* 0x7C */ float field_0x7C;
    /* 0x80 */ float field_0x80;
    /* 0x84 */ float field_0x84;
    /* 0x88 */ float field_0x88;
    /* 0x8C */ float field_0x8C;
    /* 0x90 */ float field_0x90;
    /* 0x94 */ float field_0x94;
    /* 0x98 */ float field_0x98;
    /* 0x9C */ Vector3 m_movementDelta; // Displacement accumulated this frame (inferred).
    /* 0xA8 */ float field_0xA8;        /* the constructor stores 10 */
    /* 0xAC */ float field_0xAC;        /* the constructor stores 50, EggLastMech's 700 */
    /* 0xB0 */ float field_0xB0;        /* the constructor stores 50 */
    /* 0xB4 */ float field_0xB4;        /* the constructor stores 6, EggLastMech's 2 */
    /* 0xB8 */ float field_0xB8;        /* the constructor stores 30 degrees in radians */
};
CHECK_OFFSETOF(EnemyCharInfo, m_commandUnit, 0x64);
CHECK_OFFSETOF(EnemyCharInfo, field_0x78, 0x78);
CHECK_OFFSETOF(EnemyCharInfo, m_movementDelta, 0x9C);
CHECK_OFFSETOF(EnemyCharInfo, field_0xA8, 0xA8);
CHECK_OFFSETOF(EnemyCharInfo, field_0xAC, 0xAC);
CHECK_OFFSETOF(EnemyCharInfo, field_0xB4, 0xB4);
CHECK_OFFSETOF(EnemyCharInfo, field_0xB8, 0xB8);
CHECK_SIZEOF(EnemyCharInfo, 0xBC);

/* Creates the character info of an enemy (0x801A0030; name inferred). */
boost::shared_ptr<EnemyCharInfo> CreateEnemyCharInfo(CharInfo::Id id);

#endif
