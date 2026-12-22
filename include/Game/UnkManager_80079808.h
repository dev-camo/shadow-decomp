#ifndef GAME_UNKMANAGER_80079808_H
#define GAME_UNKMANAGER_80079808_H

#include <dolphin/types.h>
#include "Game/Singleton.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

/* The state at 0x70C of UnkManager_80079808 (placeholder name; the original class is unknown).
 * fn_8016F0CC reads it as 0xC-byte entries of three words; only the two entries that
 * its guard loop walks are mapped and the size is not known. */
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

/* An entry of the table of 0x4C-byte entries at 0x728 (placeholder name). Four members are
 * mapped: the word at 0xC that fn_8016EEC0 returns, the count at 0x20 that fn_8016EF84 returns, the
 * word at 0x28 that fn_8016F280 returns (the SAVEPOINT gadget reads it for entry 0) and the
 * counters at 0x2C that the attack callback of FallBuildingHolder uses. */
class UnkEntry_80178B5C {
  public:
    /* Words that fn_8016EF08 (0x0), fn_8016EF00 (0x4) and fn_8016EEF8 (0x8) set and fn_8016EED0
     * and fn_8016EEC8 return (meanings unknown). */
    /* 0x00 */ s32 field_0x0;
    /* 0x04 */ s32 field_0x4;
    /* 0x08 */ s32 field_0x8;
    /* fn_8016EEC0 returns it. TGiHissatu opens its hero display while it is 2 for entry 0 and
     * its dark display while it is 1 (meaning unknown; signed because TGiHissatu compares it as
     * a signed word). */
    /* 0x0C */ s32 field_0xC;
    /* TGiCommandWindowImpl picks the weapon icon from it while fn_8016EED0 returns 1 (meaning
     * unknown). */
    /* 0x10 */ s32 field_0x10;
    /* Set by fn_8016EEE0 (meaning unknown). */
    /* 0x14 */ s32 field_0x14;
    /* TGiCommandWindowImpl picks the vehicle icon from it while fn_8016EEC8 returns 11 or 12
     * (meaning unknown). */
    /* 0x18 */ s32 field_0x18;
    /* TGiCommandWindowImpl's draw callback shows it with three digits (meaning unknown). */
    /* 0x1C */ s32 field_0x1C;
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

/* An entry of the two rows of saved checkpoints in UnkManager_80079808 (placeholder name; layout
 * from fn_8016F344, fn_8016F3A0 and fn_8016F3D4, which index the rows and the entries). */
class UnkCheckpointEntry_8016F344 {
  public:
    /* Clears the three rotation floats (USA 0x80178DE4). */
    UnkCheckpointEntry_8016F344();

    /* The position vector that fn_8016F3D4 and fn_8016F4E8 store. */
    /* 0x00 */ Fn8040Vector3 field_0x0;
    /* The three rotation floats that fn_8016F3D4 stores. */
    /* 0x0C */ UnkRotation3 field_0xC;
    /* Set by fn_8016F3D4 when it stores the entry; fn_8016F3A0 counts the set flags of the first
     * row. */
    /* 0x18 */ u8 field_0x18;
    /* 0x19 */ u8 field_0x19[0x1C - 0x19];
};
CHECK_SIZEOF(UnkCheckpointEntry_8016F344, 0x1C);

/* The first 0x70C bytes of UnkManager_80079808: its starting values and the two rows of saved
 * checkpoints (placeholder name; a separate class because its constructor, USA 0x80178D9C, is a
 * function of its own that UnkManager_80079808's constructor calls first). */
class UnkCheckpoints_80178D9C {
  public:
    UnkCheckpoints_80178D9C();

    /* fn_8016F4E8 clears it (meaning unknown). */
    /* 0x000 */ u32 field_0x0;
    /* fn_80178B80 copies these two to field_0x88.field_0x8 and field_0x88.field_0xC of
     * lbl_8057D6A0 (meanings unknown). */
    /* 0x004 */ u32 field_0x4;
    /* 0x008 */ float field_0x8;
    /* The two rows of 32 saved checkpoints (see fn_8016F344). */
    /* 0x00C */ UnkCheckpointEntry_8016F344 field_0xC[2][32];
};
CHECK_SIZEOF(UnkCheckpoints_80178D9C, 0x70C);

/* A manager of the players' counters and the stage's checkpoints (placeholder name after its
 * accessor, USA (GUPE8P) 0x80079808; the class has no RTTI). Only the members that
 * FallBuildingHolder, the SECRETKEY gadget's file and the checkpoint selection screen use are
 * mapped. */
class UnkManager_80079808 : public Sonicteam::System::Singleton<UnkManager_80079808>,
                            public UnkCheckpoints_80178D9C {
  public:
    UnkManager_80079808();

    /* Returns null for a negative index. Callers must keep the index below 2.
     * Matching workaround: the inline helper is inferred. Both reset loops contain the
     * negative index test from fn_80178B5C. Direct indexing shortens both loops and a call
     * to fn_80178B5C stays out of line. Revisit if the original declaration is found. */
    UnkEntry_80178B5C *GetEntry(int index) {
        if (index >= 0) {
            return &field_0x728[index];
        }
        return 0;
    }

    /* 0x70C */ UnkState_8016F0CC field_0x70C;
    /* The SECRETKEY gadget's file passes its address to fn_803357F4 when it adds a key. It follows
     * the two mapped entries of field_0x70C; whether it belongs to that record is unknown. */
    /* 0x724 */ u32 field_0x724;
    /* The two entries that fn_80178B5C returns. */
    /* 0x728 */ UnkEntry_80178B5C field_0x728[2];
    /* 0x7C0 */ u8 field_0x7C0[0x7C4 - 0x7C0];
};
CHECK_OFFSETOF(UnkManager_80079808, field_0xC, 0xC);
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
/* For a positive amount, returns at once if the first word of either entry has reached its second
 * word. It also returns if the third word of entry index is positive, or if the amount is not
 * positive and the byte at 0xC8 of the global at 0x8057D6A0 is set. Otherwise it adds amount to
 * the first word of entry index and stores back the word that fn_8016F21C returns a pointer to
 * (called with pointers to that word, the word at 0x805E6808 and the entry's second word)
 * (behaviour inferred from its body). The attack callback of FallBuildingHolder passes 1 and 900. */
void fn_8016F0CC(UnkState_8016F0CC *state, int index, int amount);
/* Stores value in the first word of entry index, then stores back the word that fn_8016F21C
 * returns a pointer to (called with pointers to that word, the word at 0x805E6808 and the entry's
 * second word) (behaviour from its body). The boss's FeverShadow state passes 1 and 30000. */
void fn_8016F178(UnkState_8016F0CC *state, int index, int value);
/* Returns state->field_0x0[0][1], the bound that fn_8016F0CC checks entry 0's first word
 * against (behaviour from its body). */
int fn_8016F1C0(const UnkState_8016F0CC *state);
/* Returns a reference to value clamped to low and high (behaviour from its body and its two
 * helpers): fn_8016F250 returns its first argument when it is at least the second, else the
 * second, and fn_8016F268 returns its first argument only when it is below the second, so a
 * result equal to high is returned as the reference to high. The parameters are references:
 * Diablon's callers keep each literal bound in its own .sdata slot. */
const s32 &fn_8016F21C(const s32 &value, const s32 &low, const s32 &high);
const s32 &fn_8016F250(const s32 &a, const s32 &b);
const s32 &fn_8016F268(const s32 &a, const s32 &b);
/* Subtract 1 from the third word of entry index when it is positive (fn_8016F094), or add 1 to it
 * (fn_8016F0B4) (behaviour from their bodies). */
void fn_8016F094(UnkState_8016F0CC *state, int index);
void fn_8016F0B4(UnkState_8016F0CC *state, int index);
/* Returns the entry of the table at 0x728 with the given index, or null for a negative index
 * (behaviour inferred). */
UnkEntry_80178B5C *fn_80178B5C(UnkManager_80079808 *manager, int index);
/* Adds delta to the entry's word at 0x28 through fn_8016F288 and adds what that returns to the
 * entry's count (behaviour from its body). */
void fn_80178B20(UnkEntry_80178B5C *entry, s32 delta);
/* Clear the entry's words at 0x0, 0x4, 0x8, 0x10, 0x14 and 0x18 (fn_8016EF10), store value
 * (fn_8016EF74, declared with the count functions below), set the word to 50 when bit 3 of the
 * current act's flags in the table at USA 0x804C4A18 is set and to 0 otherwise (fn_8016F2DC),
 * clear the counters (fn_8016F62C) and the state's two rows, storing bound as each row's second
 * word (fn_8016F1C8) (behaviour from their bodies). */
void fn_8016EF10(UnkEntry_80178B5C *entry);
void fn_8016F2DC(s32 *word);
void fn_8016F62C(UnkCounters_8016F5B8 *counters);
void fn_8016F1C8(UnkState_8016F0CC *state, int bound);
/* Clears the manager's words at 0x0 and 0x4 and sets the stage's starting values from the
 * current act's parameters (behaviour from the start of its body). */
void fn_8016F4E8(UnkManager_80079808 *manager);
/* Resets count: its value from the save data (the member at 0x70 of the save's game record when
 * lbl_8057D6A0.field_0xCC.field_0x59 is set, otherwise, in mode 1, the global's member at 0x5C of
 * field_0xCC for stage 0x2C6 and the record's member at 0x64 for other stages, and 5 in other
 * modes) and its frame from the global frame count (behaviour from its body). */
void fn_8016EFE8(UnkCount_8016EF8C *count);
s32 fn_8016EF8C(UnkCount_8016EF8C *count, int amount);
/* Returns the entry's word at 0xC (behaviour from its body; the parameter type is inferred from
 * TGiHissatu::Update, its only caller, which passes the entry that fn_80178B5C returns). */
s32 fn_8016EEC0(const UnkEntry_80178B5C *entry);
/* Return the entry's word at 0x8 (fn_8016EEC8) and its first word (fn_8016EED0) (behaviour from
 * their bodies; the parameter types are inferred from TGiCommandWindowImpl, which passes the
 * entry that fn_80178B5C returns). */
s32 fn_8016EEC8(const UnkEntry_80178B5C *entry);
s32 fn_8016EED0(const UnkEntry_80178B5C *entry);
/* Sets the entry's word at 0x18 (behaviour from its body). */
void fn_8016EED8(UnkEntry_80178B5C *entry, int value);
/* Set the entry's words at 0xC (fn_8016EEF0), 0x8 (fn_8016EEF8), 0x4 (fn_8016EF00), and 0x0
 * (fn_8016EF08) (behaviour from their bodies; entry must be non-null, unchecked). */
void fn_8016EEF0(UnkEntry_80178B5C *entry, int value);
void fn_8016EEF8(UnkEntry_80178B5C *entry, int value);
void fn_8016EF00(UnkEntry_80178B5C *entry, int value);
void fn_8016EF08(UnkEntry_80178B5C *entry, int value);
/* Set the entry's words at 0x14 (fn_8016EEE0) and 0x10 (fn_8016EEE8) (behaviour from their
 * bodies). Player::Shadow::ShadowWeapon stores the held weapon's two type words there. */
void fn_8016EEE0(UnkEntry_80178B5C *entry, int value);
void fn_8016EEE8(UnkEntry_80178B5C *entry, int value);
/* Return (fn_8016EF30), add to (fn_8016EF38) and set (fn_8016EF74) the count at
 * &entry->field_0x1C (behaviour from their bodies). fn_8016EF38 keeps the count between 0 and 999
 * and returns it. */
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
/* Returns the vector of entry index of row row (behaviour from its body). The rows start at 0xC
 * of the manager, 0x380 bytes apart, and hold 32 entries of 0x1C bytes; an entry holds a vector at
 * 0x0, three rotation floats at 0xC and a flag byte at 0x18. */
Fn8040Vector3 *fn_8016F344(UnkManager_80079808 *manager, int index, int row);
/* Returns how many of the 32 entries of the first row have their flag byte set (behaviour from its
 * body). */
int fn_8016F3A0(UnkManager_80079808 *manager);
/* Returns the position vector of entry manager->field_0x0 in row index (behaviour from its
 * body). */
const Fn8040Vector3 *fn_8016F380(UnkManager_80079808 *manager, s32 index);
/* Returns 0 when index is 32 or more. Otherwise stores the word at 0x90 and the float at 0x94 of
 * lbl_8057D6A0 at 0x4 and 0x8, stores the vector, the three floats of rotation and a set flag
 * byte in entry index of both rows, raises the word at 0x0 to index when it is lower, and returns 1
 * (behaviour inferred from its body; the second row's copy also changes the vector's x by an
 * amount computed from the row number).
 * Matching workaround: rotation is non-const because MWCC hoists rotation->x/y/z out of the
 * 2-iteration loop when it is const, whereas the original reloads them each iteration. Revisit if
 * a const form reproduces the per-iteration loads. */
int fn_8016F3D4(UnkManager_80079808 *manager, const Fn8040Vector3 *position, UnkRotation3 *rotation,
                int index);
}

/* Returns the rotation of entry manager->field_0x0 in row index (behaviour from its body; C++
 * linkage). */
const UnkRotation3 *fn_8016F360(UnkManager_80079808 *manager, s32 index);

#endif
