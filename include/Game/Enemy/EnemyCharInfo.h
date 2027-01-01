#ifndef GAME_ENEMY_ENEMYCHARINFO_H
#define GAME_ENEMY_ENEMYCHARINFO_H

#include "Game/Math/AdjustAngle.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Math/NearZero.h"
#include "Game/Math/Geometry.h"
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
    /* Scaled frame time in seconds, or zero during a camera demo (USA (GUPE8P) 0x8019FFE0).
     * Name inferred from the timer and movement updates in EggLastMech. */
    float GetDeltaTime();
    /* Calls the handler immediately if set (USA 0x8019FED0, name inferred). ReceiveCommand
     * checks both pointers and deletes the BindCommand after this call. */
    void DispatchCommand(CharCommand *command);

    /* Both turns take a world position. Each axis turns by at most turnSpeed times
     * GetDeltaTime(). A negative speed selects m_turnSpeed. AdjustAngle wraps the difference
     * across +/-pi, but the final tests compare the angles directly.
     *
     * Names are inferred. The PS2 release (SLUS-21261) inlines TurnYawToPosition in
     * EggShadowAndroidAI (0x555598) and EggLastMech's states (0x60DE14, 0x60E240 and 0x60E37C)
     * and TurnToPosition in EggShadowAndroidAI (0x554EDC). The North American Xbox copies
     * (0x110E30 and 0x12D0C0) take the character in ecx.
     *
     * Both copy the difference vector before using it. The PS2 calls to the copy constructor
     * are at 0x555578, 0x60DDF4, 0x60E220, 0x60E35C and 0x554EC8. The spelling is inferred. */

    /* Returns true if the remaining yaw error is below 0.0001 radians (USA 0x8029EB5C). */
    bool TurnYawToPosition(const Vector3 &target, float turnSpeed) {
        Vector3 direction = Vector3(target - m_position);
        float yaw = std::atan2(-direction.x, -direction.z);
        float speed = (turnSpeed < 0.0f ? m_turnSpeed : turnSpeed) * GetDeltaTime();
        m_rotation.y = AdjustAngle(yaw, m_rotation.y, speed);
        if (IsNearEqual(yaw, m_rotation.y)) {
            return true;
        }
        return false;
    }
    /* Turns toward the target's yaw and pitch, limiting pitch to m_maxPitch either way.
     * Both errors must be below 0.0001 radians. Roll moves toward zero but does not affect
     * the result (USA 0x8029E488). */
    bool TurnToPosition(const Vector3 &target, float turnSpeed) {
        Vector3 direction = Vector3(target - m_position);
        Angle2 angles = ForwardToAngles(direction);
        float speed = (turnSpeed < 0.0f ? m_turnSpeed : turnSpeed) * GetDeltaTime();
        if (angles.x > m_maxPitch) {
            angles.x = m_maxPitch;
        } else if (angles.x < -m_maxPitch) {
            angles.x = -m_maxPitch;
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
    /* The PS2 constructor (SLUS-21261, 0x48D18C to 0x48D1D0) sets these three vectors to
     * (0, 0, -1), (0, 1, 0) and (1, 1, 1), with 1 in each fourth component. No reader is known. */
    /* 0x78 */ Vector3 field_0x78;
    /* 0x84 */ Vector3 field_0x84;
    /* 0x90 */ Vector3 field_0x90;
    /* 0x9C */ Vector3 m_movementDelta; // Displacement accumulated this frame (inferred).
    /* 0xA8 */ float field_0xA8;        /* the constructor stores 10 */
    /* 0xAC */ float m_moveSpeed;       /* Target speed in EggLastMech, in units per second. */
    /* 0xB0 */ float field_0xB0;        /* the constructor stores 50 */
    /* 0xB4 */ float m_turnSpeed;       /* Default turn speed in radians per second. */
    /* 0xB8 */ float m_maxPitch;        /* Pitch limit in radians, initially 30 degrees. */
};
CHECK_OFFSETOF_GC(EnemyCharInfo, m_commandUnit, 0x64);
CHECK_OFFSETOF_GC(EnemyCharInfo, field_0x78, 0x78);
CHECK_OFFSETOF_GC(EnemyCharInfo, field_0x84, 0x84);
CHECK_OFFSETOF_GC(EnemyCharInfo, field_0x90, 0x90);
CHECK_OFFSETOF_GC(EnemyCharInfo, m_movementDelta, 0x9C);
CHECK_OFFSETOF_GC(EnemyCharInfo, field_0xA8, 0xA8);
CHECK_OFFSETOF_GC(EnemyCharInfo, m_moveSpeed, 0xAC);
CHECK_OFFSETOF_GC(EnemyCharInfo, m_turnSpeed, 0xB4);
CHECK_OFFSETOF_GC(EnemyCharInfo, m_maxPitch, 0xB8);
CHECK_SIZEOF_GC(EnemyCharInfo, 0xBC);
CHECK_SIZEOF_PS2(EnemyCharInfo, 0x100);

/* Creates the character info of an enemy (0x801A0030; name inferred). */
boost::shared_ptr<EnemyCharInfo> CreateEnemyCharInfo(CharInfo::Id id);

#endif
