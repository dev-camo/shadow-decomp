#ifndef GAME_ENEMYCHARINFO_H
#define GAME_ENEMYCHARINFO_H

#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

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
    virtual void fn_801DC980(CharCommand *command);
    virtual bool fn_80073634();

    /* Creates a CharCommandUnit in field_0x64 and assigns handler to its handler (0x8019FD64;
     * behaviour from its body, name a placeholder; the const reference is inferred). */
    void fn_8019FD64(const CharCommandHandler &handler);
    /* Returns a float that depends on fn_802039D8 for lbl_8057D6A0's record at 0xA8 (0x8019FFE0);
     * EggLastMech uses it as its update time (behaviour inferred). */
    float fn_8019FFE0();
    /* Passes command to the handler of the command unit at 0x64 through fn_8019FEF8, which calls
     * the handler only when it is set (0x8019FED0; behaviour from its body, name a placeholder).
     * fn_801DC980 calls it for a command of type 0x1A. */
    void fn_8019FED0(CharCommand *command);

    /* 0x64 */ boost::shared_ptr<CharCommandUnit> field_0x64;
    /* The constructor copies the position here; EggLastMech's update copies it here before it
     * moves (meaning inferred). */
    /* 0x6C */ Fn8040Vector3 field_0x6C;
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
    /* 0x9C */ Fn8040Vector3 field_0x9C; /* the constructor copies the zero vector lbl_805E07A0 */
    /* 0xA8 */ float field_0xA8;         /* the constructor stores 10 */
    /* 0xAC */ float field_0xAC;         /* the constructor stores 50, EggLastMech's 700 */
    /* 0xB0 */ float field_0xB0;         /* the constructor stores 50 */
    /* 0xB4 */ float field_0xB4;         /* the constructor stores 6, EggLastMech's 2 */
    /* 0xB8 */ float field_0xB8;         /* the constructor stores 30 degrees in radians */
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

/* Turns chara's m_rotation.y toward the direction of target with fn_8012773C, by at most turnSpeed
 * times fn_8019FFE0's result (field_0xB4 instead of a negative turnSpeed), and returns whether the
 * angle is within 0.0001 of that direction (fn_801C455C) (USA (GUPE8P) 0x8029EB5C; behaviour from
 * its body, name a placeholder). The boss's AI states pass 4 or -1, and the EggShadowAndroid AI's Jump
 * state (0x8029E820) passes its target's position and 10. */
extern "C" bool fn_8029EB5C(EnemyCharInfo *chara, const Fn8040Vector3 &target, float turnSpeed);

/* Turns chara toward target about two axes: m_rotation.y toward the direction's yaw and
 * m_rotation.x toward its pitch (fn_8040F760) limited to field_0xB8 either way, with m_rotation.z
 * going to 0, each by at most turnSpeed times fn_8019FFE0's result (field_0xB4 instead of a
 * negative turnSpeed). Returns whether the yaw and the limited pitch are both within 0.0001 of the
 * new angles (USA (GUPE8P) 0x8029E488; behaviour from its body, name a placeholder). The
 * EggShadowAndroid AI's RejectHoming state passes its target's position and 10. */
extern "C" bool fn_8029E488(EnemyCharInfo *chara, const Fn8040Vector3 &target, float turnSpeed);

#endif
