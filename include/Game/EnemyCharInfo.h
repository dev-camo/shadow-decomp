#ifndef GAME_ENEMYCHARINFO_H
#define GAME_ENEMYCHARINFO_H

#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8012773C.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"
#include <cmath>

/* Original RTTI name, with CharInfo as its only base: the character info of an enemy
 * (Enemy::m_charInfo). Its constructor (0x801A0280; fn_801A0030 allocates 0xBC bytes for it)
 * installs the vtable at 0x38 and initialises every member from 0x64 through 0xB8, and its
 * destructor (0x801A0218) releases the shared pointer at 0x64. The meanings of the members from
 * 0x78 are unknown. */
class EnemyCharInfo : public CharInfo {
  public:
    EnemyCharInfo(int arg0);
    virtual ~EnemyCharInfo();
    /* The overrides in EnemyCharInfo's vtable (0x8019FF24 and 0x8019FD5C), named after the slots
     * they replace. */
    virtual void ReceiveCommand(CharCommand *command);
    virtual bool fn_80073634();

    /* Creates a CharCommandUnit in field_0x64 and assigns handler to its handler (0x8019FD64;
     * behaviour from its body, name a placeholder; the const reference is inferred). */
    void fn_8019FD64(const CharCommandHandler &handler);
    /* Returns a float that depends on CurrentStage::IsCameraDemoActive for g_gameState's record at
     * 0xA8 (0x8019FFE0); EggLastMech uses it as its update time (behaviour inferred). */
    float fn_8019FFE0();
    /* Passes command to the handler of the command unit at 0x64 through fn_8019FEF8, which calls
     * the handler only when it is set (0x8019FED0; behaviour from its body, name a placeholder).
     * ReceiveCommand calls it for a command of type 0x1A. */
    void fn_8019FED0(CharCommand *command);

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
        m_rotation.y = fn_8012773C(yaw, m_rotation.y, speed);
        if (fn_801C455C(yaw, m_rotation.y)) {
            return true;
        }
        return false;
    }
    /* Turns m_rotation.y to the direction's yaw, m_rotation.x to its pitch (fn_8040F760), limited
     * to field_0xB8 either way, and m_rotation.z to 0. Returns whether the yaw and the pitch are
     * within 0.0001 of these angles then (USA (GUPE8P) 0x8029E488; behaviour from its body, name a
     * placeholder). */
    bool fn_8029E488(const Vector3 &target, float turnSpeed) {
        Vector3 direction = Vector3(target - m_position);
        Vector2 angles = fn_8040F760(direction);
        float speed = (turnSpeed < 0.0f ? field_0xB4 : turnSpeed) * fn_8019FFE0();
        if (angles.x > field_0xB8) {
            angles.x = field_0xB8;
        } else if (angles.x < -field_0xB8) {
            angles.x = -field_0xB8;
        }
        m_rotation.y = fn_8012773C(angles.y, m_rotation.y, speed);
        m_rotation.x = fn_8012773C(angles.x, m_rotation.x, speed);
        m_rotation.z = fn_8012773C(0.0f, m_rotation.z, speed);
        if (!fn_801C455C(angles.y, m_rotation.y)) {
            return false;
        }
        if (fn_801C455C(angles.x, m_rotation.x)) {
            return true;
        }
        return false;
    }

    /* 0x64 */ boost::shared_ptr<CharCommandUnit> field_0x64;
    /* The constructor copies the position here; EggLastMech's update copies it here before it
     * moves (meaning inferred). */
    /* 0x6C */ Vector3 field_0x6C;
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
    /* 0x9C */ Vector3 field_0x9C; /* the constructor copies the zero vector lbl_805E07A0 */
    /* 0xA8 */ float field_0xA8;   /* the constructor stores 10 */
    /* 0xAC */ float field_0xAC;   /* the constructor stores 50, EggLastMech's 700 */
    /* 0xB0 */ float field_0xB0;   /* the constructor stores 50 */
    /* 0xB4 */ float field_0xB4;   /* the constructor stores 6, EggLastMech's 2 */
    /* 0xB8 */ float field_0xB8;   /* the constructor stores 30 degrees in radians */
};
CHECK_OFFSETOF(EnemyCharInfo, field_0x78, 0x78);
CHECK_OFFSETOF(EnemyCharInfo, field_0x9C, 0x9C);
CHECK_OFFSETOF(EnemyCharInfo, field_0xA8, 0xA8);
CHECK_OFFSETOF(EnemyCharInfo, field_0xAC, 0xAC);
CHECK_OFFSETOF(EnemyCharInfo, field_0xB4, 0xB4);
CHECK_OFFSETOF(EnemyCharInfo, field_0xB8, 0xB8);
CHECK_SIZEOF(EnemyCharInfo, 0xBC);

/* Returns a new EnemyCharInfo built with arg0 (0x801A0030; behaviour from its body, name a
 * placeholder). */
extern "C" boost::shared_ptr<EnemyCharInfo> fn_801A0030(int arg0);

#endif
