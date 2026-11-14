#ifndef GAME_ENEMYWEAPON_H
#define GAME_ENEMYWEAPON_H

#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;

/* Original RTTI name, with no bases: the weapon an enemy carries. Its vtable (0x8053B218, USA) has
 * the destructor (0x801AB888) and one more slot (0x801AB4F4), which EggPawnBase calls with the
 * frame time; the vtable pointer sits at 0x64, after the members declared before the first virtual
 * function. The methods below are the ones the EggPawn file calls; their names are placeholders and
 * their parameter spellings are inferred from those calls. The members other than the byte at 0x0
 * are not recovered here. */
class EnemyWeapon {
  public:
    /* The constructor (0x801AB904, USA) copies owner to 0x4 and stores kind through 0x801AB754. */
    EnemyWeapon(const boost::weak_ptr<CharInfo> &owner, int kind);

    /* fn_801AA830 and fn_801AA868 call slot 0x18 and slot 0x14 of the object at 0xC when there is
     * one. */
    void fn_801AA830();
    void fn_801AA868();
    /* When there is an object at 0xC, passes the addresses of the members at 0x14 and 0x20, offset,
     * that object's word at 0x14 and -1 to fn_80221BA8 (0x801AA8A0, USA). */
    void fn_801AA8A0(const Fn8040Vector3 &offset);
    /* Stores value at 0x44 (0x801AA8E4, USA). */
    void fn_801AA8E4(float value);
    void fn_801AB3F0();
    void fn_801AB650(Fn8040Matrix34 *matrix);

    /* 0x00 */ unsigned char field_0x0; /* EggPawnBase clears it before calling fn_801AB3F0 */
    // Unclassified storage: the constructor sets up a weak pointer at 0x4 and further members.
    /* 0x01 */ unsigned char field_0x1[0x64 - 0x1];

    /* Declared out of line because the members are stored as bytes: the original (0x801AB888,
     * USA, the third word of the vtable) resets the shared pointer at 0xC through fn_801AB81C when
     * its word at 0xC is non-null, then destroys that pointer and the weak pointer at 0x4. */
    virtual ~EnemyWeapon();
    virtual void fn_801AB4F4(float dt);

  private:
    // Not copyable while the weak pointer at 0x4 is stored as bytes (declared only, as in C++03).
    EnemyWeapon(const EnemyWeapon &);
    EnemyWeapon &operator=(const EnemyWeapon &);
};
CHECK_SIZEOF(EnemyWeapon, 0x68);

#endif
