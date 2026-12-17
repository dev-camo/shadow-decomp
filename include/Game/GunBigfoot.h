#ifndef GAME_GUNBIGFOOT_H
#define GAME_GUNBIGFOOT_H

#include "Game/EnemyTemplate.h"
#include "Game/EnemyWalkerCommon.h"
#include "Game/GunBigfootAI.h"
#include "Game/UnkEnemySetData.h"
#include "Game/UnkSoundHandle_801D3DC8.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

class EnemyWeapon;
class Task;
class UnkGadgetOwner_800C9CD0;

namespace GunBigfoot {

/* GunBigfoot's placement parameters (placeholder type name), in the order of the GUN_BIGFOOT
 * parameter table. */
struct UnkGunBigfootSetData_802880E4 : public UnkEnemySetDataCommon {
    /* Matching workaround: like EggShadowAndroid's set data, this record assigns the common
     * defaults instead of deriving from UnkEnemySetData. Derived from it, the constructor is
     * emitted out of line (a weak 0x40-byte copy) instead of being expanded in GunBigfoot's
     * constructor. Revisit with UnkEnemySetData's workaround. */
    UnkGunBigfootSetData_802880E4() {
        moveRange = 200.0f;
        searchRange = 0.0f;
        searchAngle = 0.0f;
        searchWidth = 100.0f;
        searchHeight = 100.0f;
        searchHeightOffset = 0.0f;
        moveSpeedRatio = 1.0f;
        appearType = 0;
        weaponType = 0;
        offsetY = 0.0f;
    }

    /* 0x18 */ float moveSpeedRatio;
    /* 0 to 4: WAIT_CROUCH, HOVERING, DROP, ACT_ATTACKING and ZUTTO_HOVERING (the table's labels).
     * The GunBigfootAI file chooses its states by it. */
    /* 0x1C */ int appearType;
    /* 0 (VULCAN) or 1 (MISSILE). Indexes the weapon kind table and the model part table
     * unchecked. */
    /* 0x20 */ int weaponType;
    /* Added to the start height for the DROP appear type (2). The editor labels it MoveWidth for
     * the two hovering types, for which the GunBigfootAI WaitHovering state uses it as the
     * amplitude of its sideways swing. */
    /* 0x24 */ float offsetY;
};
CHECK_SIZEOF(UnkGunBigfootSetData_802880E4, 0x28);

/* Original RTTI name. Its RTTI base list (0x8052F658, USA) follows EnemyWalkerCommon and puts the
 * EnemyReferer virtual base at 0x2D8. Its vtable (0x8054F368, USA) appends to the primary part, at
 * 0x238-0x28C, the entries of its overrides of secondary-base slots, each also reached through an adjustment thunk in that
 * base's part. They are declared below in that order, after the override of fn_8019B3A8, with the
 * base names and signatures, so that EnemyParaFunc slot 0x58 is reached at 0x278 through a
 * GunBigfoot pointer as in the original.
 * GunBigfoot's override of fn_8019B3A8 (0x80287B60, USA) reuses EnemyWalkerCommon's slot at
 * 0x234; the EnemyDispFunc part reaches it through an adjustment thunk (0x802884E8, USA). */
class GunBigfoot : public EnemyWalkerCommon {
  public:
    GunBigfoot();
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
    /* Returns field_0x2B0 (inferred inline helper: the DOL keeps its weak copy after its only
     * caller, fn_8028821C). */
    Fn8040Vector3 fn_802883DC() const {
        return field_0x2B0;
    }

    /* Fires the weapon of m_setData.weaponType: fn_802879A0 (VULCAN) or fn_802875D8 (MISSILE)
     * (names inferred). */
    void fn_80287AB4();
    /* Fires a vulcan shot from model frame 0xC9F along its -z axis with sound 0x200C. */
    void fn_802879A0();
    /* Fires a homing missile from model frame 0xCD0 + field_0x29C at the targeted player's
     * target, with sound 0x201D when there is one, then advances field_0x29C. */
    void fn_802875D8();

    /* 0x270 */ UnkGunBigfootSetData_802880E4 m_setData;
    /* Created by nothing in this file: the constructor clears it and the destructor deletes the
     * weapon through its virtual destructor when it is set (type from that call, as in BkNinja and
     * EggPawn). */
    /* 0x298 */ EnemyWeapon *field_0x298;
    /* The index of the missile launcher for the next shot (fn_802875D8), counted 0 to 7 with
     * wrap-around; fn_802875C8 rewinds it to the first launcher of its group of four. */
    /* 0x29C */ unsigned int field_0x29C;
    /* Set by fn_8019B360 for the HOVERING and ZUTTO_HOVERING appear types (1 and 4).
     * GunBigfootAI's fn_8019D428 and fn_8019D1C8 choose their state by it; the WaitHovering state
     * clears it when the enemy's boundary test (fn_801A68C0) passes and the appear type is 1. */
    /* 0x2A0 */ bool field_0x2A0;
    /* Set by display event 0x1A; fn_8019B3A8 keeps the hover sound 0x6022 playing while it is set
     * and clears it every frame. */
    /* 0x2A1 */ bool field_0x2A1;
    /* Set by the GunBigfootAI HoverAttack state's Enter and by the GunAttack state's step -1 once
     * the status component's fn_8017B708 returns true; cleared by both states' Exit. While set, the
     * node callback fn_8028821C turns the gun towards field_0x2B0. */
    /* 0x2A2 */ bool field_0x2A2;
    /* The gun node's angles, eased towards the aim by fn_8028821C. */
    /* 0x2A4 */ UnkRotation3 field_0x2A4;
    /* The aim position (fn_80184C20 sets it, fn_802883DC returns it). */
    /* 0x2B0 */ Fn8040Vector3 field_0x2B0;
    /* The hover sound (fn_8019B3A8). */
    /* 0x2BC */ UnkSoundHandle_801D3DC8 field_0x2BC;
};
CHECK_SIZEOF(GunBigfoot, 0x2DC);

/* GunBigfoot::GunBigfootTask (class name from RTTI): the GUN_BIGFOOT gadget. */
class GunBigfootTask : public EnemyTemplate<GunBigfoot, GunBigfootAI> {
  public:
    GunBigfootTask(Task *parent, UnkGadgetOwner_800C9CD0 *owner);
    virtual ~GunBigfootTask();
    /* Allocates the enemy under task layer 14 (name inferred). */
    static void Create(UnkGadgetOwner_800C9CD0 *owner);
    static const char *s_name;
};
CHECK_SIZEOF(GunBigfootTask, 0x390);

} // namespace GunBigfoot

#endif
