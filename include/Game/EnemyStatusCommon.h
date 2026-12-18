#ifndef GAME_ENEMYSTATUSCOMMON_H
#define GAME_ENEMYSTATUSCOMMON_H

#include "Game/EnemyStatFunc.h"
#include "Game/EnemyReferer.h"
#include "Game/MotionSequenceModule.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class Enemy;
class EnemyTarget;

/* The object at EnemyStatusCommon 0x08 (placeholder type name after its constructor, 0x801AA430,
 * USA, which clears the word at 0x0 and constructs a shared pointer at 0x4 and a member at 0xC).
 * The methods below are the ones EnemyStatusCommon's slots 0x7C, 0x84, 0x88 and 0x8C call; their
 * names are placeholders. */
class Unk801AA430 {
  public:
    Unk801AA430();
    /* Calls 0x801AA344 (USA) and destroys the members at 0xC and 0x4 (0x801AA384, USA). */
    ~Unk801AA430();

    void fn_801A95F8(unsigned char arg0, unsigned char arg1);
    void fn_801A9508(int arg0);
    void fn_801A9540(int arg0);
    /* Passes -2, arg0 and a constant twice to slot 0x48 of the object at 0x4 when it is not null
     * (behaviour from its body). */
    void fn_801A95B4(float arg0);
    void fn_801A96C4(unsigned int arg0);
    void fn_801A9784(unsigned int arg0);
    /* Passes arg0 and -1 to slot 0x58 of the object at 0x4 when it is not null (behaviour from
     * its body). */
    void fn_801A9578(unsigned int arg0);
    /* Stores the two bytes at 0x54 and 0x55 of the attack collision the object at 0x4 holds
     * (behaviour from its body). */
    void fn_801A9844(unsigned char arg0, unsigned char arg1);

    /* Cleared by the constructor; EnemyStatusCommon's constructor stores its enemy here
     * (0x8018F314, USA). */
    /* 0x00 */ Enemy *m_enemy;
    // Unclassified storage (the shared pointer at 0x4 and the member at 0xC).
    /* 0x04 */ unsigned char field_0x4[0x14];

  private:
    // Not copyable while the shared pointer at 0x4 is stored as bytes (declared only, as in
    // C++03).
    Unk801AA430(const Unk801AA430 &);
    Unk801AA430 &operator=(const Unk801AA430 &);
};
CHECK_SIZEOF(Unk801AA430, 0x18);
CHECK_OFFSETOF(Unk801AA430, field_0x4, 0x4);

/* Original RTTI name. Its RTTI base list (0x8053ACD0, USA) has EnemyReferer at 0x3C and
 * MotionSequenceModule at 0x0. EnemyStatusCommon's constructor stores the enemy in the
 * EnemyReferer pointer. Its vtable (0x8053ACE4, USA) replaces the destructor and both of
 * MotionSequenceModule's virtual functions. The copies of its constructor and destructor
 * (0x8018F3AC, 0x8018EAA4) follow EnemyStatusCommon's (0x8018F294, 0x8018EA30); whether the
 * two are defined in the class is not determined. */
class EnemyMotionSequenceModule : public MotionSequenceModule, public EnemyReferer {
  public:
    /* Clears the EnemyReferer pointer and field_0x40 (0x8018F3AC, USA). */
    EnemyMotionSequenceModule();
    virtual ~EnemyMotionSequenceModule();
    /* Slot 0x0C (0x801A9314, USA). Reads the flags byte at 0x7 of the current entry. With flag 0x2
     * set, returns true when slot 0x54 of the enemy's status interface returns false; otherwise,
     * with flag 0x4 set, returns whether field_0x30 is greater than fn_8040EA90(4) + 2; otherwise
     * returns false. */
    virtual bool fn_800C954C();
    /* Slot 0x10 (0x801A9288, USA). Clears field_0x40 and selects the group whose index slot 0x48
     * of the enemy's parameter interface returns, as fn_800C9484 does. */
    virtual bool fn_800C9528();

    /* 0x40 */ bool field_0x40;
};
CHECK_SIZEOF(EnemyMotionSequenceModule, 0x44);

/* Argument of slot 0xD0 (placeholder name). Its implementation reads a
 * SonicteamUSA::System::Collision::CollisionResultList pointer from the first word; this
 * argument's own type and whether slot 0xD0 takes it by pointer or reference are not recovered. */
struct Unk801A8258Argument;

/* Original RTTI name. Its vtable replaces all 44 EnemyStatFunc slots, then adds a pure slot (0xB8,
 * named after the first known implementation, BkWingSmallBase's), the virtual destructor (0xBC)
 * and five slots; the parameter lists of 0xC0-0xCC are not recovered. */
class EnemyStatusCommon : public virtual EnemyReferer, public EnemyStatFunc {
  public:
    /* The original (0x8018F294) constructs and initialises the members. */
    EnemyStatusCommon();

    // Matching workaround: slots 0xB8 and 0xBC are declared before the EnemyStatFunc overrides.
    // MWCC creates a derived class's adjustment thunks in this class's declaration order: this
    // order gives BkWorm's thunks (0x8019339C-0x801933BC, USA) their original order, which
    // declaring the added slots after the overrides does not. The slot offsets are the same
    // either way. Revisit if a later file shows a different order.
    virtual int fn_80191A58() = 0;
    virtual ~EnemyStatusCommon();
    virtual void fn_801A9138();
    virtual void fn_801A8CE8();
    virtual void fn_801A86A8(float);
    virtual void fn_801A8440(float);
    virtual void fn_801A83D8(float);
    virtual void fn_801A833C(float);
    // The members defined in the class have no out-of-line definition: the DOL keeps the EggPawn
    // file's copies (0x8017B61C-0x8017B8D4, USA), among that file's copies for EggPawn's vtable,
    // in the order in which they are declared here (the order the compiler emits them in).
    /* Records index in field_0x70. For a negative index returns the result of the motion
     * sequence's slot 0x10, called through its vtable (MotionSequenceModule's fn_800C9528 selects
     * the group field_0x24; EnemyMotionSequenceModule's override clears field_0x40 and selects the
     * group index that the enemy's parameter interface returns). Otherwise clears
     * m_motionSequence.field_0x40 and returns fn_800C9484's result for index, except that without
     * flag an index that is already the current group only returns true. */
    virtual bool fn_8017B61C(int index, bool flag) {
        field_0x70 = index;
        if (index < 0) {
            return m_motionSequence.fn_800C9528();
        }
        m_motionSequence.field_0x40 = false;
        if (flag) {
            return m_motionSequence.fn_800C9484(index);
        }
        if (index != m_motionSequence.m_groupIndex) {
            return m_motionSequence.fn_800C9484(index);
        }
        return true;
    }
    virtual int fn_8017B6F8() const {
        return m_motionSequence.m_groupIndex;
    }
    virtual unsigned char fn_8017B700() {
        return m_motionSequence.m_finished;
    }
    virtual unsigned char fn_8017B708() {
        return m_motionSequence.field_0x1B;
    }
    virtual void fn_8017B710(unsigned char value) {
        field_0x6C = value;
    }
    virtual void fn_8017B718(unsigned char value) {
        field_0x6D = value;
    }
    virtual unsigned char fn_8017B720() {
        return field_0x6C;
    }
    virtual void fn_801A7FA0();
    virtual unsigned char fn_8017B728() {
        return field_0x6D;
    }
    virtual bool fn_801A8494();
    virtual unsigned char fn_8017B730() {
        return field_0x88;
    }
    virtual unsigned char fn_8017B738() {
        return field_0x8A;
    }
    virtual unsigned char fn_8017B740() {
        return field_0x8C;
    }
    virtual unsigned char fn_8017B748() {
        return field_0x8E;
    }
    virtual unsigned char fn_8017B750() {
        return field_0x90;
    }
    virtual unsigned char fn_8017B758() {
        return field_0x89;
    }
    virtual unsigned char fn_8017B760() {
        return field_0x8B;
    }
    virtual unsigned char fn_8017B768() {
        return field_0x8D;
    }
    virtual unsigned char fn_8017B770() {
        return field_0x8F;
    }
    virtual unsigned char fn_8017B778() {
        return field_0x91;
    }
    virtual void fn_801A8020(SonicteamUSA::System::CharaColli::AttackCallbackParam *);
    virtual int fn_8017B780() {
        return field_0x84;
    }
    virtual bool fn_801A8388(float);
    virtual void fn_8017B788(unsigned char value) {
        field_0x77 = value;
    }
    virtual void fn_8017B790(unsigned int value) {
        field_0x8.fn_801A9784(value);
    }
    virtual void fn_8017B7B4(unsigned int value) {
        field_0x8.fn_801A96C4(value);
    }
    virtual void fn_8017B7D8(unsigned char arg0, unsigned char arg1) {
        field_0x8.fn_801A95F8(arg0, arg1);
    }
    virtual void fn_8017B7FC(bool flag) {
        if (flag) {
            field_0x8.fn_801A9540(-1);
        } else {
            field_0x8.fn_801A9508(-1);
        }
    }
    virtual void fn_801A7F64(bool);
    virtual void fn_801A8608(int);
    virtual void fn_801A85B4(const boost::shared_ptr<CharInfo> &);
    virtual void fn_801A8504(const boost::shared_ptr<CharInfo> &);
    virtual void fn_801A84DC();
    virtual void fn_801A84D8();
    virtual UnkBitFlags_80014E04 *fn_8017B83C() {
        return &field_0x80;
    }
    virtual float fn_8017B844() {
        return field_0x7C;
    }
    virtual float fn_8017B84C() {
        return field_0x78;
    }
    /* Adds dt to field_0x7C and limits it to slot 0xB0's value. */
    virtual void fn_8017B854(float dt) {
        if ((field_0x7C += dt) > fn_8017B84C()) {
            field_0x7C = fn_8017B84C();
        }
    }
    virtual void fn_801A84D4();
    virtual int fn_8017B8CC() {
        return 0;
    }
    virtual bool fn_801A84AC();
    virtual float fn_8017B8D4() {
        return 0.5f * field_0x78;
    }
    virtual void fn_801A8258(Unk801A8258Argument *);

    /* 0x08 */ Unk801AA430 field_0x8;
    /* 0x20 */ EnemyMotionSequenceModule m_motionSequence; /* name from its type */
    // The enemy's Target objects (name inferred): fn_801A9138 (USA (GUPE8P)) stores
    // EnemyTarget::Create's result here.
    /* 0x64 */ boost::shared_ptr<EnemyTarget> m_targets;
    /* 0x6C */ unsigned char field_0x6C; /* the constructor stores 0 */
    /* 0x6D */ unsigned char field_0x6D; /* the constructor stores 1 */
    /* 0x70 */ int field_0x70;           /* the constructor stores -1 */
    /* 0x74 */ unsigned char field_0x74;
    /* 0x75 */ unsigned char field_0x75;
    /* 0x76 */ unsigned char field_0x76;
    /* 0x77 */ unsigned char field_0x77;
    /* 0x78 */ float field_0x78;
    /* 0x7C */ float field_0x7C;
    /* 0x80 */ UnkBitFlags_80014E04 field_0x80;
    /* 0x84 */ int field_0x84;
    // Five pairs of bytes; the constructor gives both bytes of each pair the same value, one byte
    // of .sdata per pair (USA 0x805E76E8-0x805E76EC).
    /* 0x88 */ unsigned char field_0x88;
    /* 0x89 */ unsigned char field_0x89;
    /* 0x8A */ unsigned char field_0x8A;
    /* 0x8B */ unsigned char field_0x8B;
    /* 0x8C */ unsigned char field_0x8C;
    /* 0x8D */ unsigned char field_0x8D;
    /* 0x8E */ unsigned char field_0x8E;
    /* 0x8F */ unsigned char field_0x8F;
    /* 0x90 */ unsigned char field_0x90;
    /* 0x91 */ unsigned char field_0x91;
    /* 0x94 */ float field_0x94;

  private:
    // Not copyable while the shared owner at 0x64 is stored as bytes (declared only, as in
    // C++03).
    EnemyStatusCommon(const EnemyStatusCommon &);
    EnemyStatusCommon &operator=(const EnemyStatusCommon &);
};
CHECK_SIZEOF(EnemyStatusCommon, 0x9C);

#endif
