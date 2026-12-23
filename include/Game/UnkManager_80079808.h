#ifndef GAME_UNKMANAGER_80079808_H
#define GAME_UNKMANAGER_80079808_H

#include <dolphin/types.h>
#include "Game/Singleton.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

/* Two gauges at offset 0x70C of UnkManager_80079808. Each has a value, an upper bound
 * and a count that blocks adjustments by fn_8016F0CC. Chaos Control drains the first. */
class UnkState_8016F0CC {
  public:
    /* 0x00 */ s32 field_0x0[2][3];
};

/* The state at 0x2C of an entry of the table at 0x728 of the same object (placeholder name; the
 * original class is unknown). Only the six words that fn_8016F5B8 writes are mapped. */
class UnkCounters_8016F5B8 {
  public:
    /* 0x00 */ s32 field_0x0[3];
    /* 0x0C */ s32 field_0xC[3];
};
CHECK_SIZEOF(UnkCounters_8016F5B8, 0x18);

/* A count and the frame of its last nonzero adjustment (placeholder name). fn_8016EF8C returns
 * field_0x0 at once for an amount of 0; otherwise it adds the amount, keeps field_0x0 between 0
 * and 99 (a clamp can leave it unchanged), stores the word at 0x90 of the global at 0x8057D6A0
 * (the frame count) in field_0x4 and returns field_0x0. fn_8016EF84 returns field_0x0 and
 * fn_8016EF7C field_0x4 (behaviour from their bodies, which all take its address). */
class UnkCount_8016EF8C {
  public:
    /* 0x0 */ s32 field_0x0;
    /* 0x4 */ u32 field_0x4;
};
CHECK_SIZEOF(UnkCount_8016EF8C, 0x8);

/* An entry of the table of 0x4C-byte entries at 0x728 (placeholder name). The stage status window
 * of the E3 2005 prototype (G9SJ8P, 0x801C3FD4) prints five of its words: "X:%s", "A:%s",
 * "B:%s" and "Y:%s" are the commands of the buttons and "Bullet:%3d" is the word at 0x1C. The names
 * of these members and of the types of the commands are inferred from the labels. */
class UnkEntry_80178B5C {
  public:
    /* What a button does now; 0 is nothing. The names are the texts that the prototype's window
     * prints for the numbers (tables at 0x804223F0, 0x80422440 and 0x80422488 there). It has none
     * for the last value of X and the last two of B: their names are inferred from the commands
     * that Player::Control::UserInput sets them for. */
    enum CommandX { COMMAND_X_WEAPON = 1, COMMAND_X_VEHICLE, COMMAND_X_SLIDING };
    enum CommandB {
        COMMAND_B_LIGHT_DASH = 1,
        COMMAND_B_PICKUP,
        COMMAND_B_CAST,
        COMMAND_B_WEAPON_CHANGE,
        COMMAND_B_THROW,
        COMMAND_B_TURN_OVER,
        COMMAND_B_DARK_SPIN_DASH,
        COMMAND_B_SLIDING,
        COMMAND_B_SPIN_DASH,
        COMMAND_B_CANCEL,
        COMMAND_B_GET_ON_VEHICLE,
        COMMAND_B_CONTROL_VEHICLE
    };
    enum CommandY { COMMAND_Y_CHAOS_BLAST = 1, COMMAND_Y_CHAOS_CONTROL, COMMAND_Y_CAST };

    /* Player::Control::UserInput sets the four words. */
    /* 0x00 */ s32 m_commandX;
    /* 0x04 */ s32 m_commandA; /* always 0 */
    /* 0x08 */ s32 m_commandB;
    /* 0x0C */ s32 m_commandY; /* signed because TGiHissatu compares it as a signed word */
    /* The class kind of the weapon that the player holds (Weapon::WeaponBase::GetField0x18), or 0.
     * TGiCommandWindowImpl picks the weapon icon from it while X uses the weapon. */
    /* 0x10 */ s32 field_0x10;
    /* The type of that weapon (Weapon::WeaponBase::GetType), or 0; fn_8016EEE0 sets it. */
    /* 0x14 */ s32 field_0x14;
    /* The type of the vehicle that the player drives or can get on
     * (Vehicle::TVehicleBase::fn_801B6938). TGiCommandWindowImpl picks the vehicle icon from it
     * while B gets on a vehicle or controls it. */
    /* 0x18 */ s32 field_0x18;
    /* The ammunition that the player has left; TGiCommandWindowImpl's draw callback shows it with
     * three digits. */
    /* 0x1C */ s32 m_bulletCount;
    /* fn_8016EF84 returns its count; fn_8016EF8C adds to it. The EggLastMech boss tests the count
     * for entry 0, and the continue and time-up actions test it for 0 (meaning unknown). */
    /* 0x20 */ UnkCount_8016EF8C field_0x20;
    /* 0x28 */ s32 field_0x28; /* fn_8016F280 returns it */
    /* 0x2C */ UnkCounters_8016F5B8 field_0x2C;
    /* TGiCommandWindowImpl sets the frame of the CarMeter scene from 1 less field_0x44 divided
     * by field_0x48, without a zero check (meanings unknown). */
    /* 0x44 */ float field_0x44;
    /* 0x48 */ float field_0x48;
};
CHECK_OFFSETOF(UnkEntry_80178B5C, field_0x20, 0x20);
CHECK_SIZEOF(UnkEntry_80178B5C, 0x4C);

/* The selection screen reads the saved flag from player 0. The implicit constructor, whose copy is
 * at USA (GUPE8P) 0x80178DE4, sets only the rotation. */
class UnkCheckpointEntry_8016F344 {
  public:
    /* 0x00 */ Vector3 m_position;
    /* 0x0C */ UnkRotation3 m_rotation;
    /* 0x18 */ bool m_saved;
};
CHECK_SIZEOF(UnkCheckpointEntry_8016F344, 0x1C);

/* The data of the checkpoints (placeholder name).
 * Matching workaround: this class level is inferred, and no copy of its constructor is known. The
 * manager's constructor calls the checkpoints' one (USA (GUPE8P) 0x80178D9C), which only constructs
 * the entries, and the PS2 release (SLUS-21261) keeps the same call (at 0x2FC7DC to 0x2FC810). The
 * compiler does that only to a function that contains a call that could be expanded as well, here
 * this level's constructor. With the members in UnkCheckpoints_80178D9C itself the manager's
 * constructor differs, whether the checkpoints' one is implicit, empty in the class or defined in
 * the source file. Whether the level is a base of that class, as here, or stands between it and the
 * manager cannot be told. Revisit when a release names the class or has a copy. */
struct UnkCheckpointData_80178D9C {
    /* 0x000 */ int m_currentIndex;
    /* fn_80178B80 restores this clock on continue. */
    /* 0x004 */ u32 m_savedFrame;
    /* 0x008 */ float m_savedTime;
    /* 0x00C */ UnkCheckpointEntry_8016F344 m_checkpoints[2][32];
};
CHECK_SIZEOF(UnkCheckpointData_80178D9C, 0x70C);

/* The six methods (names and signatures inferred) access only the first 0x70C bytes of the
 * manager. All six use the thiscall convention in the Xbox version. */
class UnkCheckpoints_80178D9C : public UnkCheckpointData_80178D9C {
  public:
    /* The current stage must be in the stage table. Slot 0 receives the start positions
     * and rotations, with all saved flags clear. */
    void ResetCheckpoints();

    /* The SAVEPOINT priority used as the index must be nonnegative. Indices of 32
     * or more are rejected. Saving a lower index updates the clock but keeps the
     * higher index for the next spawn.
     * Matching workaround: the rotation reference is mutable. With a const reference MWCC
     * moves the three loads outside the loop. Revisit if a const form keeps them inside. */
    bool SaveCheckpoint(const Vector3 &position, UnkRotation3 &rotation, int index);
    int CountCheckpoints() const;

    /* Both players use the highest saved index, initially 0. SavePoint::OnSelect
     * also requests individual positions by index. Player and slot are unchecked. */
    const Vector3 &GetCurrentPosition(s32 player) const;
    const UnkRotation3 &GetCurrentRotation(s32 player) const;
    const Vector3 &GetCheckpointPosition(int index, int player) const;
};
CHECK_SIZEOF(UnkCheckpoints_80178D9C, 0x70C);

/* Manages player counters and stage checkpoints. The placeholder name follows the
 * accessor at USA 0x80079808. The class has no RTTI. */
class UnkManager_80079808 : public Sonicteam::System::Singleton<UnkManager_80079808>,
                            public UnkCheckpoints_80178D9C {
  public:
    UnkManager_80079808();

    /* 0x70C */ UnkState_8016F0CC field_0x70C;
    /* The SECRETKEY gadget's file passes its address to fn_803357F4 when it adds a key. It follows
     * the two mapped entries of field_0x70C; whether it belongs to that record is unknown. */
    /* 0x724 */ u32 field_0x724;
    /* The two entries that fn_80178B5C returns. */
    /* 0x728 */ UnkEntry_80178B5C field_0x728[2];
    /* 0x7C0 */ u8 field_0x7C0[0x7C4 - 0x7C0];
};
CHECK_OFFSETOF(UnkManager_80079808, m_checkpoints, 0xC);
CHECK_OFFSETOF(UnkManager_80079808, field_0x70C, 0x70C);
CHECK_OFFSETOF(UnkManager_80079808, field_0x724, 0x724);
CHECK_SIZEOF(UnkManager_80079808, 0x7C4);

extern "C" {
/* Resets the checkpoints, the state at 0x70C and both player entries. Calls fn_80335808
 * on the word at 0x724. Stage start passes true to initialize both counts. Restart passes
 * false to update only the first count. */
void fn_80178C54(UnkManager_80079808 *manager, bool resetCounts);
/* On continue, resets the state at 0x70C, restores the saved clock values, decrements
 * the first count if positive and resets both player entries. */
void fn_80178B80(UnkManager_80079808 *manager);
/* Adds to the selected gauge and clamps the result. A full gauge blocks gains for
 * both gauges. A positive count blocks all adjustments to its gauge. The
 * byte at 0xC8 of lbl_8057D6A0 blocks nonpositive adjustments when set. */
void fn_8016F0CC(UnkState_8016F0CC *state, int index, int amount);
/* Sets a gauge directly, clamping the value between zero and its upper bound.
 * FeverShadow sets the second gauge to 30000. */
void fn_8016F178(UnkState_8016F0CC *state, int index, int value);
/* The upper bound of the first gauge. */
int fn_8016F1C0(const UnkState_8016F0CC *state);
/* Subtract 1 from the third word of entry index when it is positive (fn_8016F094), or add 1 to it
 * (fn_8016F0B4) (behaviour from their bodies). */
void fn_8016F094(UnkState_8016F0CC *state, int index);
void fn_8016F0B4(UnkState_8016F0CC *state, int index);
/* Returns the entry of the table at 0x728 with the given index, or null for a negative index
 * (behaviour inferred). Callers must keep the index below 2. */
UnkEntry_80178B5C *fn_80178B5C(UnkManager_80079808 *manager, int index);
/* Adds delta to the entry's word at 0x28 through fn_8016F288 and adds what that returns to the
 * entry's count (behaviour from its body). */
void fn_80178B20(UnkEntry_80178B5C *entry, s32 delta);
/* Clear the entry's m_commandX, m_commandA and m_commandB (not m_commandY) and its words at 0x10,
 * 0x14 and 0x18 (fn_8016EF10), store value (fn_8016EF74, declared with the count functions below),
 * set the word to 50 when bit 3 of the current act's flags in the table at USA 0x804C4A18 is set
 * and to 0 otherwise (fn_8016F2DC), clear the counters (fn_8016F62C) and the state's two rows,
 * storing bound as each row's second word (fn_8016F1C8) (behaviour from their bodies). */
void fn_8016EF10(UnkEntry_80178B5C *entry);
void fn_8016F2DC(s32 *word);
void fn_8016F62C(UnkCounters_8016F5B8 *counters);
void fn_8016F1C8(UnkState_8016F0CC *state, int bound);
/* Resets count: its value from the save data (the member at 0x70 of the save's game record when
 * lbl_8057D6A0.field_0xCC.field_0x59 is set, otherwise, in the stage sequence mode MODE_STORY, the
 * global's member at 0x5C of field_0xCC for stage 0x2C6 and the record's member at 0x64 for other
 * stages, and 5 in other modes) and its frame from the global frame count (behaviour from its
 * body). */
void fn_8016EFE8(UnkCount_8016EF8C *count);
s32 fn_8016EF8C(UnkCount_8016EF8C *count, int amount);
/* Returns the entry's m_commandY (behaviour from its body; the parameter type is inferred from
 * TGiHissatu::Update, its only caller, which passes the entry that fn_80178B5C returns). */
s32 fn_8016EEC0(const UnkEntry_80178B5C *entry);
/* Return the entry's m_commandB (fn_8016EEC8) and m_commandX (fn_8016EED0) (behaviour from
 * their bodies; the parameter types are inferred from TGiCommandWindowImpl, which passes the
 * entry that fn_80178B5C returns). */
s32 fn_8016EEC8(const UnkEntry_80178B5C *entry);
s32 fn_8016EED0(const UnkEntry_80178B5C *entry);
/* Sets the entry's word at 0x18 (behaviour from its body). */
void fn_8016EED8(UnkEntry_80178B5C *entry, int value);
/* Set the entry's m_commandY (fn_8016EEF0), m_commandB (fn_8016EEF8), m_commandA (fn_8016EF00)
 * and m_commandX (fn_8016EF08) (behaviour from their bodies; entry must be non-null, unchecked). */
void fn_8016EEF0(UnkEntry_80178B5C *entry, int value);
void fn_8016EEF8(UnkEntry_80178B5C *entry, int value);
void fn_8016EF00(UnkEntry_80178B5C *entry, int value);
void fn_8016EF08(UnkEntry_80178B5C *entry, int value);
/* Set the entry's words at 0x14 (fn_8016EEE0) and 0x10 (fn_8016EEE8) (behaviour from their
 * bodies). Player::Shadow::ShadowWeapon stores the held weapon's two type words there. */
void fn_8016EEE0(UnkEntry_80178B5C *entry, int value);
void fn_8016EEE8(UnkEntry_80178B5C *entry, int value);
/* Return (fn_8016EF30), add to (fn_8016EF38) and set (fn_8016EF74) the count at
 * &entry->m_bulletCount (behaviour from their bodies). fn_8016EF38 keeps the count between 0 and
 * 999 and returns it. */
s32 fn_8016EF30(const s32 *count);
s32 fn_8016EF38(s32 *count, int amount);
void fn_8016EF74(s32 *count, int value);
/* Set the floats at 0x48 (fn_8016F66C) and 0x44 (fn_8016F674) of an entry when passed
 * &entry->field_0x44 (behaviour from their bodies). */
void fn_8016F66C(float *meter, float value);
void fn_8016F674(float *meter, float value);
/* Returns the count's field_0x0 (behaviour from its body). */
s32 fn_8016EF84(const UnkCount_8016EF8C *count);
/* Returns the count's field_0x4, the frame of its last nonzero adjustment (behaviour from its
 * body). TGiRingChallenge's draw callback tests frame - field_0x4 < 180 (unsigned) as one of
 * the three conditions that ask its paused Zanki scene to open. */
u32 fn_8016EF7C(const UnkCount_8016EF8C *count);
/* Returns at once when amount is 0. Otherwise adds amount to field_0x0[index] when index is 0 to
 * 2, then, for any index, copies the word at 0x90 of the global at 0x8057D6A0 into
 * field_0xC[index] (behaviour inferred from its body). The attack callback of FallBuildingHolder
 * passes 2 and 200. */
void fn_8016F5B8(UnkCounters_8016F5B8 *counters, int index, int amount);
/* Stores the word at 0x90 of the global at 0x8057D6A0 in *value (behaviour inferred from its
 * body). */
void fn_803357F4(u32 *value);
/* Returns *value (behaviour from its body). TGiRingChallenge passes the manager's field_0x724,
 * which fn_803357F4 stamped when a key was last added. */
u32 fn_803357B0(const u32 *value);
/* Returns 0 when the byte at 0xB1 of the global at 0x8057D6A0 is set, otherwise the count that
 * fn_8011BE9C returns: the number of keys held (behaviour from its body; the parameter is unused, and
 * TGiRingChallenge passes the manager's field_0x724). */
u32 fn_803357B8(const u32 *value);
/* Stores the word at 0x90 of the global at 0x8057D6A0 in *value, then calls fn_8011BE14 when the
 * byte at 0xB1 of that global is set. fn_80178C54 passes the manager's field_0x724. */
void fn_80335808(u32 *value);
/* Returns the word that value points to (behaviour from its body). The SAVEPOINT gadget passes
 * the word at 0x28 of entry 0 of the table at 0x728. */
s32 fn_8016F280(const s32 *value);
/* Adds amount to *value. When the sum is 1000 or more, keeps the remainder of its division by 1000
 * and returns the quotient; when it is negative, stores 0; otherwise leaves it. It returns 0 in the
 * last two cases (behaviour from its body; the int result is inferred:
 * Player::Shadow::ShadowExecuter, which passes the word at 0x28 of an entry and -1, ignores it). */
s32 fn_8016F288(s32 *value, int amount);
}

#endif
