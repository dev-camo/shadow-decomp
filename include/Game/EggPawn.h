#ifndef GAME_EGGPAWN_H
#define GAME_EGGPAWN_H

#include "Game/EnemyWalker.h"
#include "layout_check.h"

class UnkGadgetOwner_800C9CD0;

/* Original RTTI name. Method names are the slot placeholders of the classes that introduce them;
 * the declaration order of the overrides reached through secondary bases is the order of their
 * entries appended to the primary vtable (0x258-0x2A0 of the USA vtable 0x8052D034). */
class EggPawnBase : public EnemyWalker {
  public:
    EggPawnBase();
    virtual ~EggPawnBase();
    virtual void fn_8019B3A8(float dt);
    virtual float fn_8017C5CC(int);
    virtual int fn_8017C5A8(int);
    virtual float fn_8017C584(int);
    virtual Fn8040Vector3 fn_8017C494(int);
    virtual float fn_8017C48C();
    virtual int fn_8017C3D4(int);
    virtual int fn_8017C3CC();
    virtual int fn_8017C70C();
    virtual int fn_80191A58();
    virtual void fn_801A84DC();
    virtual void fn_8019B360(UnkGadgetOwner_800C9CD0 *owner);
    virtual void fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner);
    virtual void fn_801A7FA0();
    virtual void fn_801A8020(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);
    virtual int fn_8017E14C() const;
    virtual int fn_8017EE98();
    virtual int fn_8019B4C8();
    virtual int fn_8018019C();
    virtual int fn_8017FA78();
    virtual int fn_8019B4D0();
    virtual int fn_8019B4D8();
    virtual int fn_80180C58();
    virtual float fn_80181F04() const;
    virtual void fn_8019B3A0();
    virtual void fn_801919C0();
    virtual bool fn_8019B40C(UnkEnemyDispEvent_8019B40C *event);
    virtual void fn_8019B408(EnemyMotionEventArg &event);

    bool fn_8017C8B4(); // returns the byte at 0x270
    int fn_8017C8BC();  // returns the word at 0x294
    int fn_8017C8C4();  // returns the word at 0x298

    // Unclassified storage: the constructor (0x8017D620) and the destructor (0x8017D52C) set up
    // and release the members here, whose types are not recovered yet.
    /* 0x270 */ unsigned char field_0x270[0x84];
};
CHECK_SIZEOF(EggPawnBase, 0x2F8);

#endif
