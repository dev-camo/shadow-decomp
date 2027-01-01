#ifndef GAME_SOUND_ISNDAUDIOTABLEUNIT_H
#define GAME_SOUND_ISNDAUDIOTABLEUNIT_H

#include "Game/Stage/StageId.h"
#include <dolphin/types.h>
#include "layout_check.h"

class RelocatableFile;

/* The bits of SE_TABLE::flags (names inferred from the uses). */
enum SETableFlag {
    SE_TABLE_RENEW = 0x1,       /* adds SE_OPTION_RENEW to the options (with SE_OPTION_TABLE) */
    SE_TABLE_SEQUENCE = 0x2,    /* a whole sequence; it gets one of the slots 38 to 42 */
    SE_TABLE_POSITION = 0x4,    /* adds SE_OPTION_POSITION to the options (with SE_OPTION_TABLE) */
    SE_TABLE_NO_PAN = 0x8,      /* the pan does not follow the position */
    SE_TABLE_RANGE_LIMIT = 0x10 /* beyond the range the sound does not start and ends early */
};

/* A sound effect's record in the sound/AudioData*.bin files, which are read in place. The name is
 * from an unstripped PS2 binary of Sonic Heroes, whose records are shorter (0xC bytes); the member
 * names are inferred. */
struct SE_TABLE {
    /* 0x00 */ const char *name; /* LoadTable relocates the name offset into a pointer. */
    /* 0x04 */ s32 id;
    /* 0x08 */ s8 bank;
    /* 0x09 */ s8 number;  /* the sound's number in the bank; negative for a record without sound */
    /* 0x0A */ s16 volume; /* a percentage of full volume that is added to the volume; 0 for none */
    /* 0x0C */ u8 range;   /* in units of 100; 0 for 400 (GetRange in SoundEffectRange.h) */
    /* 0x0D */ u8 count;   /* the sound's length in frames; 0 for 120 */
    /* 0x0E */ u8 flags;   /* SETableFlag */
    /* 0x0F */ u8 priority;  /* larger is more important, but 10 is the lowest (CreateNewCall) */
    /* 0x10 */ s32 useCount; /* how often GetDataFromID gave the record out this frame */
    /* 0x14 */ s32 useLimit; /* the limit for useCount; 0 for none */
};
CHECK_SIZEOF(SE_TABLE, 0x18);

/* The start of a sound file's data (name inferred, like the member names: LoadTable copies them
 * into the group's m_entries and m_count). */
struct AudioTableHeader {
    /* 0x0 */ SE_TABLE *entries;
    /* 0x4 */ s32 count;
};
CHECK_SIZEOF(AudioTableHeader, 0x8);

/* One loaded sound file (name inferred, like the member names: LoadTable sets the members and
 * ReleaseTable clears them). */
struct AudioTableGroup {
    AudioTableGroup();

    /* 0x0 */ s32 m_count;
    /* 0x4 */ SE_TABLE *m_entries;
    /* 0x8 */ void *m_data; /* the file, from the file manager's Load; freed with FreeMemory */
    /* 0xC */ RelocatableFile *m_relocatableFile;
};
CHECK_SIZEOF(AudioTableGroup, 0x10);

/* The records of the sound effects in eight groups, one loaded file each: seven fixed files and the
 * stage's file. The audio manager creates it with new, loads the fixed files at once and the
 * stage's file for each stage (AudioManager::SetStageSE), and unloads the groups before it deletes
 * it.
 *
 * The class has no RTTI. Its name is from messages of the North American Xbox release, whose
 * LoadTable (0x25D800) prints "AudioTableUnit : load %s" and "AudioTableUnit : not found %s". In
 * Sonic Heroes LoadTable, ReleaseTable, GetDataFromID, GetTblFromID and GetTblNumFromID are
 * functions of its class IsndSE, and their names are from an unstripped PS2 binary of that game.
 * The other names are inferred. */
class AudioTableUnit {
  public:
    /* The groups, named after their files, AudioDataSystem.bin to AudioDataEnemy.bin. The stage's
     * file is one of those in the table in IsndAudioTableUnit.cpp. */
    enum Group {
        GROUP_SYSTEM,
        GROUP_GADGET,
        GROUP_WEAPON,
        GROUP_PLAYER,
        GROUP_PLAYER_HERO,
        GROUP_PLAYER_DARK,
        GROUP_ENEMY,
        GROUP_STAGE,
        GROUP_COUNT
    };

    AudioTableUnit();
    ~AudioTableUnit();
    /* Clears the use count of every loaded record (name inferred). The audio manager calls it each
     * frame. */
    void ClearUseCounts();
    /* Returns the group of a sound id, or null when GetTblNumFromID finds none. */
    AudioTableGroup *GetTblFromID(u16 id);
    /* Returns the index of the group that bits 12 to 15 of a sound id select (0xE: GROUP_SYSTEM, 1
     * to 6: that group, 7 to 9: GROUP_STAGE), or -1 for the other values. The PS2 release
     * (SLUS-21261) has this function at 0x306200 and calls it where it expands GetTblFromID in
     * GetDataFromID. This DOL has no copy left: the only caller, GetTblFromID, expands it. */
    int GetTblNumFromID(u16 id);
    /* Returns the record of sound id from its group, or null when there is none, when its number is
     * negative or when its use limit is reached. A record with a limit counts its uses here. */
    SE_TABLE *GetDataFromID(u16 id);
    /* Unloads the group (deletes the RelocatableFile and frees the file) when it is loaded. Returns
     * false only for a value that is not a group. A group must stay loaded while sound slots use
     * its records (IsndCallSE::m_entry): they are in the file, which it frees (FreeMemory at USA
     * (GUPE8P) 0x801D8654). */
    bool ReleaseTable(Group index);
    /* Loads the file of the group; stage selects the file of GROUP_STAGE. Returns LoadTable's
     * result, or false for a value that is not a group or a stage that is not in the table (name
     * inferred). */
    bool LoadGroup(Stage::Id stage, Group index);
    /* Unloads the group, then loads path into it with the file manager's Load, makes a
     * RelocatableFile of it and takes its record list. Returns false for a value that is not a
     * group or when the file is not found. The unload frees the old file (FreeMemory at USA
     * 0x801D87CC), with the same requirement as ReleaseTable. The file must be a valid sound file:
     * the RelocatableFile that new returns is stored (0x801D8820) and read without a null test, and
     * the record pointer and count at the start of its data are read without checks (0x801D882C to
     * 0x801D8838). */
    bool LoadTable(const char *path, Group index);

    /* 0x00 */ AudioTableGroup m_groups[GROUP_COUNT]; /* name inferred */
};
CHECK_SIZEOF(AudioTableUnit, 0x80);

#endif
