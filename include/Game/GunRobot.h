#ifndef GAME_GUNROBOT_H
#define GAME_GUNROBOT_H

#include "Game/EnemyWalker.h"
#include "layout_check.h"

class UnkGadgetOwner_800C9CD0;

/* Original RTTI name; GunRobotAI's constructor casts the enemy's display component to it. Only
 * the destructor, the overrides and the member function GunRobotAI calls are declared, and its
 * own storage is not classified. The overrides reached through secondary bases are declared in
 * the order of their entries appended to the primary vtable (0x258-0x2A0 of the USA vtable
 * 0x8053801C); each entry is identified by the adjustment thunk in the secondary vtables that
 * branches to the same function. Method names are the slot placeholders of the classes that
 * introduce them. */
class GunRobot : public EnemyWalker {
  public:
    /* The original (0x80196154, USA) deletes the object held at 0x2DC through its virtual
     * destructor and clears the pointer. If the weak pointer to an effect element at 0x2F0 has
     * not expired, it sets bit 0x10 of the element's word at 0x18 and zeroes its words at
     * 0x48-0x50. It then destroys that weak pointer and runs EnemyWalker's destructor. */
    virtual ~GunRobot();
    virtual float fn_8017C5CC(int);
    virtual int fn_8017C5A8(int);
    virtual float fn_8017C584(int);
    virtual Fn8040Vector3 fn_8017C494(int) const;
    virtual float fn_8017C48C() const;
    virtual int fn_8017C3D4(int);
    virtual int fn_8017C3CC();
    virtual int fn_8017C70C() const;
    virtual int fn_80191A58();
    virtual bool fn_801A84AC();
    virtual void fn_801A84DC();
    virtual void fn_801919C0();
    virtual void fn_8019B3A0();
    virtual void fn_801834D4();
    virtual void fn_8019B408(EnemyMotionEventArg &event);
    virtual bool fn_8019B40C(UnkEnemyDispEvent_8019B40C *event);
    virtual float fn_8019B4E8() const;
    virtual int fn_8017E14C() const;
    virtual int fn_8017EE98();
    virtual int fn_8019B4C8();
    virtual int fn_8018019C() const;
    virtual int fn_8017FA78();
    virtual int fn_8019B4D0();
    virtual int fn_80180C58();
    virtual void fn_8019B360(UnkGadgetOwner_800C9CD0 *owner);
    virtual void fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner);
    virtual void fn_801A7FA0();

    int fn_801954DC(); // returns the word at 0x28C

    // Unclassified storage up to the shared EnemyReferer base, which its type record (base list
    // 0x8052FB68, USA) places at 0x2F8.
    /* 0x270 */ unsigned char field_0x270[0x2F8 - 0x270];
};
CHECK_SIZEOF(GunRobot, 0x2FC);

#endif
