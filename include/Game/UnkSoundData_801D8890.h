#ifndef GAME_UNKSOUNDDATA_801D8890_H
#define GAME_UNKSOUNDDATA_801D8890_H

#include <dolphin/types.h>
#include "layout_check.h"

class UnkTable_8040E61C;

/* A sound record of the sound/AudioData*.bin files (placeholder name; the layout comes from its
 * readers in Game/fn_801D844C.cpp, Game/fn_801D88EC.cpp, Game/fn_801D9964.cpp and the audio
 * manager). The records are read in place in the loaded file. */
struct UnkSoundEntry_801D852C {
    /* Returns the distance up to which the sound is heard: 100 times field_0xC, or 400 when
     * field_0xC is 0 (behaviour from its body; the role is inferred from its callers, which
     * compare it with fn_801D9964's distance). */
    float fn_801D9BCC() const;

    /* 0x00 */ u8 field_0x0[0x4 - 0x0];
    /* 0x04 */ s32 field_0x4; /* the sound id that fn_801D852C looks for */
    /* 0x08 */ u8 field_0x8;  /* copied to the sound's field_0x1 */
    /* Copied to the sound's field_0x2. While it is negative, fn_801D852C does not give the
     * record out. */
    /* 0x09 */ s8 field_0x9;
    /* When it is not 0, the volume passed on is moved by 127 * 0.01 * field_0xA, so it reads as a
     * percentage of full volume (inferred). */
    /* 0x0A */ s16 field_0xA;
    /* 0x0C */ u8 field_0xC; /* the distance in units of 100 (see fn_801D9BCC) */
    /* The sound's time in frames: the starting value of its countdowns; 0 selects 120. */
    /* 0x0D */ u8 field_0xD;
    /* Bit 0x8: a positioned sound does not request a pan update (fn_801D9688). Bit 0x10: beyond
     * the record's distance fn_801D9608 returns true, and the audio manager then does not renew an
     * existing slot's countdown; fn_801D898C cuts the countdown to 1 once the volume falls below
     * -110. */
    /* 0x0E */ u8 field_0xE;
    /* 0x0F */ u8 field_0xF; /* read by the audio manager */
    /* How often fn_801D852C gave the record out while a limit is set; cleared by fn_801D844C. */
    /* 0x10 */ s32 field_0x10;
    /* 0x14 */ s32 field_0x14; /* the limit for field_0x10; 0 for none */
};
CHECK_SIZEOF(UnkSoundEntry_801D852C, 0x18);

/* The start of the first array of a sound file's table (placeholder name): the records and their
 * count (member names inferred: fn_801D875C copies them into the group's m_entries and m_count). */
struct UnkSoundFileHeader_801D875C {
    /* 0x0 */ UnkSoundEntry_801D852C *entries;
    /* 0x4 */ s32 count;
};
CHECK_SIZEOF(UnkSoundFileHeader_801D875C, 0x8);

/* One loaded sound file (placeholder name): the records, the file and the table built from it.
 * Member names inferred from their use: the constructor clears them, fn_801D875C sets them (the
 * record list and its count from the start of the table's first array, the file itself, the table
 * built from it), fn_801D8600 frees and clears them, and fn_801D852C and fn_801D844C read the count
 * and the records. */
struct UnkSoundGroup_801D88D4 {
    UnkSoundGroup_801D88D4();

    /* 0x0 */ s32 m_count;
    /* 0x4 */ UnkSoundEntry_801D852C *m_entries;
    /* 0x8 */ void *m_data; /* the file, from the file manager's Load; freed with fn_80049B34 */
    /* 0xC */ UnkTable_8040E61C *m_table;
};
CHECK_SIZEOF(UnkSoundGroup_801D88D4, 0x10);

/* The sound records of eight groups, one loaded file each: seven fixed files and the stage's file
 * (placeholder name). The audio manager creates it with new, keeps it as its word at 0x8, loads
 * groups 0 to 6 with fn_801D8680, and its fn_801D6340 loads group 7 with fn_801D8680(stage, 7);
 * it unloads groups 0 to 6 with fn_801D8600 before it deletes it. */
class UnkSoundData_801D8890 {
  public:
    UnkSoundData_801D8890();
    ~UnkSoundData_801D8890();
    /* Clears field_0x10 of every loaded record. */
    void fn_801D844C();
    /* Returns the group of a sound id, or null when GetGroupIndex finds none. */
    UnkSoundGroup_801D88D4 *fn_801D8498(u16 id);
    /* Returns the index of the group that bits 12 to 15 of a sound id select (0xE: group 0, 1 to
     * 6: that group, 7 to 9: group 7), or -1 for the other values (name inferred). The PS2 release
     * (SLUS-21261) has this function at 0x306200 and calls it where it expands fn_801D8498 in
     * fn_801D852C. This DOL has no copy left: the only caller, fn_801D8498, expands it. */
    int GetGroupIndex(u16 id);
    /* Returns the record of sound id from its group, or null when there is none, when its
     * field_0x9 is negative or when its limit (field_0x14) is reached; each record given out
     * while a limit is set adds one to its field_0x10. */
    UnkSoundEntry_801D852C *fn_801D852C(u16 id);
    /* Unloads group index (deletes the table and frees the file) when it is loaded. Returns
     * false only for an index outside 0 to 7. A group must stay loaded while sound slots use its
     * records (UnkSound_801D9888::m_entry): the record list comes from the table built on the file
     * that it frees (fn_80049B34 at USA 0x801D8654), and that table borrows the file (see
     * UnkTable_8040E61C). */
    bool fn_801D8600(int index);
    /* Loads file kind into group kind: kinds 0 to 6 are AudioDataSystem, Gadget, Weapon, Player,
     * PlayerHero, PlayerDark and Enemy, and kind 7 the stage file of stage from the table in
     * Game/fn_801D844C.cpp. Returns fn_801D875C's result, or false for another kind or a stage
     * that is not in the table. */
    bool fn_801D8680(int stage, int kind);
    /* Unloads group index, then loads path into it with the file manager's Load and builds its
     * table and its record list. Returns false for an index outside 0 to 7 or when the file is not
     * found. The unload frees the old file (fn_80049B34 at USA 0x801D87CC), with the same
     * requirement as fn_801D8600. The file must be a valid sound file: the table that new returns
     * is stored (0x801D8820) and read without a null test, and its field_0x14 and the record
     * pointer and count at the start of its first array are read without checks (0x801D882C to
     * 0x801D8838). */
    bool fn_801D875C(const char *path, int index);

    /* 0x00 */ UnkSoundGroup_801D88D4 m_groups[8]; /* name inferred: indexed by group number */
};
CHECK_SIZEOF(UnkSoundData_801D8890, 0x80);

#endif
