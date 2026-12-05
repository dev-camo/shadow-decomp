#ifndef GAME_GUNBIGFOOT_H
#define GAME_GUNBIGFOOT_H

#include "Game/EnemyWalkerCommon.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

namespace GunBigfoot {

/* Original RTTI name. Its RTTI base list (0x8052F658, USA) follows EnemyWalkerCommon and puts the
 * EnemyReferer virtual base at 0x2D8. Only the members that the GunBigfootAI file uses are
 * declared. Its vtable (0x8054F368, USA) appends to the primary part, at 0x238-0x28C, the entries
 * of its overrides of secondary-base slots, each also reached through an adjustment thunk in that
 * base's part. They are declared below in that order, after the override of fn_8019B3A8, with the
 * base names and signatures, so that EnemyParaFunc slot 0x58 is reached at 0x278 through a
 * GunBigfoot pointer as in the original.
 * GunBigfoot's override of fn_8019B3A8 (0x80287B60, USA) reuses EnemyWalkerCommon's slot at
 * 0x234; the EnemyDispFunc part reaches it through an adjustment thunk (0x802884E8, USA). */
class GunBigfoot : public EnemyWalkerCommon {
  public:
    /* The original (0x80288004, USA) deletes the object held at 0x298 through its virtual
     * destructor when set and clears the pointer, calls fn_801D455C on the UnkSoundHandle_801D3DC8
     * at 0x2BC, and when the Unk802CD448 pointer at 0x1BC is set and its fn_802CD420 returns
     * non-null, passes that result, 0xC9E, 0 and 0 to fn_80415808; then it runs
     * EnemyWalkerCommon's destructor. */
    virtual ~GunBigfoot();
    virtual void fn_8019B3A8(float dt);                                                     // 0x234
    virtual void fn_801A7FA0();                                                             // 0x238
    virtual void fn_801A8020(SonicteamUSA::System::CharaColli::AttackCallbackParam *param); // 0x23C
    virtual int fn_80191A58();                                                              // 0x240
    virtual unsigned char fn_8017B748();                                                    // 0x244
    virtual unsigned char fn_8017B770();                                                    // 0x248
    virtual bool fn_801A84AC();                                                             // 0x24C
    virtual void fn_801A84DC();                                                             // 0x250
    virtual void fn_801919C0();                                                             // 0x254
    virtual void fn_8019B3A0();                                                             // 0x258
    virtual void fn_8019B408(EnemyMotionEventArg &event);                                   // 0x25C
    virtual bool fn_8019B40C(UnkEnemyDispEvent_8019B40C *event);                            // 0x260
    virtual float fn_8019B4E8() const;                                                      // 0x264
    virtual int fn_8017E14C() const;                                                        // 0x268
    virtual int fn_8017EE98();                                                              // 0x26C
    virtual int fn_8019B4C8();                                                              // 0x270
    virtual int fn_8018019C();                                                              // 0x274
    /* EnemyParaFunc slot 0x58; GunBigfoot's implementation (0x8028742C) returns 7. The
     * GunBigfootAI GunAttack and WaitActAttack states pass the result to EnemyStatFunc slot
     * 0x20. */
    virtual int fn_8017FA78();                                // 0x278
    virtual int fn_8019B4D0();                                // 0x27C
    virtual int fn_80180C58();                                // 0x280
    virtual float fn_8019B4E0() const;                        // 0x284
    virtual void fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner); // 0x288
    virtual void fn_8019B360(UnkGadgetOwner_800C9CD0 *owner); // 0x28C

    /* Keeps only bit 2 of field_0x29C (behaviour from its body; membership inferred from its body
     * and callers). */
    void fn_802875C8();

    /* Inferred inline helper (membership and parameter type from its body, which adds 0x2B0 to r3
     * and assigns r4's vector there). Copies vector into field_0x2B0. Defined in the class: the
     * original calls it out of line, and the DOL keeps the GunBigfootAI file's copy (0x80184C20,
     * USA), which follows its first caller there. */
    void fn_80184C20(const Fn8040Vector3 &vector) {
        field_0x2B0 = vector;
    }

    // Unclassified storage; no accesses are identified here.
    /* 0x270 */ unsigned char field_0x270[0x1C];
    // The GunBigfootAI file chooses its AI states by this value (0 to 4).
    /* 0x28C */ int field_0x28C;
    // Unclassified storage; no accesses are identified here.
    /* 0x290 */ unsigned char field_0x290[0x4];
    // The amplitude of the GunBigfootAI WaitHovering state's sideways swing, which it applies
    // when this is above 0.1.
    /* 0x294 */ float field_0x294;
    // Not typed here: the destructor deletes the object this pointer holds (see above); the
    // GunBigfootAI file does not use it.
    /* 0x298 */ unsigned char field_0x298[0x4];
    /* 0x29C */ unsigned int field_0x29C;
    // GunBigfootAI's fn_8019D428 and fn_8019D1C8 choose their state by it; the WaitHovering
    // state clears it when the enemy's boundary test (fn_801A68C0) passes and field_0x28C is 1.
    /* 0x2A0 */ unsigned char field_0x2A0;
    // Unclassified storage; no accesses are identified here.
    /* 0x2A1 */ unsigned char field_0x2A1;
    // Set by the GunBigfootAI HoverAttack state's Enter and by the GunAttack state's step -1 once
    // the status component's fn_8017B708 returns true; cleared by both states' Exit.
    /* 0x2A2 */ unsigned char field_0x2A2;
    // Unclassified storage; no accesses are identified here.
    /* 0x2A3 */ unsigned char field_0x2A3[0xD];
    /* 0x2B0 */ Fn8040Vector3 field_0x2B0;
    // Not typed here: the destructor passes 0x2BC to UnkSoundHandle_801D3DC8's fn_801D455C; the
    // GunBigfootAI file does not use it.
    /* 0x2BC */ unsigned char field_0x2BC[0x1C];

  private:
    // Reconstruction safeguard: only part of this class is declared, and its construction and
    // ownership are not recovered, so copying is not allowed (declared only, as in C++03).
    GunBigfoot(const GunBigfoot &);
    GunBigfoot &operator=(const GunBigfoot &);
};
CHECK_SIZEOF(GunBigfoot, 0x2DC);

} // namespace GunBigfoot

#endif
