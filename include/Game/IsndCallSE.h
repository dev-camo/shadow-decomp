#ifndef GAME_ISNDCALLSE_H
#define GAME_ISNDCALLSE_H

#include "Game/AudioTableUnit.h"
#include "Game/Geometry.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The bits of IsndCallSE::m_flags (names inferred from the uses). Nothing in this game sets
 * SE_FLAG_CHANGE_VOLUME, SE_FLAG_CHANGE_PITCH and SE_FLAG_POSITION_AT_START, which Exec tests. */
enum IsndCallSEFlag {
    SE_FLAG_START = 0x1,               /* Exec starts the sound */
    SE_FLAG_RENEW = 0x2,               /* set with SE_OPTION_RENEW; nothing reads the bit */
    SE_FLAG_STOP = 0x4,                /* stop at the end of the count */
    SE_FLAG_POSITION = 0x10,           /* the volume follows the distance to the position */
    SE_FLAG_CHANGE_VOLUME = 0x20,      /* pass m_volume on */
    SE_FLAG_POSITION_PAN = 0x40,       /* the pan follows the position */
    SE_FLAG_CHANGE_PAN = 0x80,         /* pass m_pan on */
    SE_FLAG_POSITION_PITCH = 0x100,    /* the pitch follows the change of the distance */
    SE_FLAG_CHANGE_PITCH = 0x200,      /* pass m_pitch on */
    SE_FLAG_POSITION_AT_START = 0x400, /* the position counts only for the start */
    SE_FLAG_RESTART = 0x4000           /* start again at the end of the count */
};

/* The options of the functions that play a sound effect (names inferred from the uses). */
enum SEOption {
    SE_OPTION_POSITION = 0x1, /* use the position */
    SE_OPTION_RENEW = 0x2,    /* the caller renews the sound while it calls again */
    SE_OPTION_RESTART = 0x4,  /* start again at the end of the count */
    SE_OPTION_PITCH = 0x20,   /* the pitch follows the change of the distance */
    SE_OPTION_TABLE = 0x40    /* add the options that the sound's record asks for */
};

/* One of the 43 sound effect slots of the audio manager. A slot plays one sound record on the voice
 * that its handle selects; the manager calls Exec each frame, which passes the changes on to the
 * manager's sound functions.
 *
 * The class has no RTTI. Its name and those of its functions come from an unstripped PS2 binary of
 * Sonic Heroes, which has the same functions in the same order, except where a comment says that
 * the name is inferred. The names of the members and parameters are inferred. */
class IsndCallSE {
  public:
    /* Stops the voice and clears the pan, the rear value, the owner, the id, the count, the flags,
     * the play count and the record. */
    void SetStop();
    /* The frame update. With SE_FLAG_START it starts the sound: it passes on the tone (for handles
     * below 0x26), the volume, the pan and the pitch, then the bank, the number and the priority
     * with the range. Otherwise, while m_count runs, it passes on the volume, pan and pitch changes
     * that the flags ask for. When m_count reaches 0, SE_FLAG_RESTART starts the sound again, once,
     * with m_startCount as the new count, and otherwise SE_FLAG_STOP stops it. */
    void Exec();
    /* Passes the pan on: m_rear in SOUND_MODE_SURROUND when it is not 0, otherwise m_pan. */
    void SetPan();
    /* Returns the pitch shift from the change of the distance to player 0 since the last call: 20
     * times the decrease, clamped to [-6144, 6144], and stores the new distance in m_distance (the
     * distance is measured from the origin while player 0 is not there). It returns 0 for the
     * first distance (m_distance was 0) and m_pitch unchanged when the last distance was more than
     * 800. */
    s16 GetOffsetPitch();
    /* Returns the pan, from -127 to 127, from the direction of the sound on the ground plane, seen
     * from the camera (the view of unit 0), scaled down within a distance of 50.
     *
     * In SOUND_MODE_MONO and while g_gameState.currentStage.isTwoPlayer is set it returns 0 at
     * once. Otherwise the camera manager must have its unit 0, whose position is copied first (USA
     * (GUPE8P) 0x801D9290). In SOUND_MODE_SURROUND it then returns 0 too (the test at 0x801D92E0),
     * after storing 0 through rear when rear is not null. */
    s8 GetOffsetPan(s8 *rear);
    /* Returns the volume for the distance from GetDistanceFromOffsetVolume: -127 at or beyond
     * m_range; otherwise 0 within a distance of 60 and beyond it a fall from 0 (30 in
     * SOUND_MODE_SURROUND), plus m_volume, clamped to at least -127 and at most m_maxVolume
     * (m_maxVolume plus 30 and at most 127 in SOUND_MODE_SURROUND). */
    s8 GetOffsetVolume();
    /* Returns volume moved by the record's percentage of full volume (SE_TABLE::volume) and clamped
     * to [-127, 127], or volume itself when that is 0. The North American Xbox release has this
     * function at 0x25DCD0 and calls it twice in its version of Exec. This DOL has no copy left:
     * Exec, the only caller, expands it. The slot must have a record. */
    s8 GetRealVol(s8 volume);
    /* Copies position when the slot follows one and position is not null (name inferred). */
    void SetPosition(const Vector3 *position);
    /* Renews the count of a sound that is playing (name inferred). count 0 stands for the record's,
     * or for 120 when that is 0 as well. SE_OPTION_RESTART sets the count of a restart and
     * SE_FLAG_RESTART, SE_OPTION_RENEW the running count and SE_FLAG_RENEW. */
    void RenewCount(u16 option, s16 count);
    /* Whether the slot has a record and a position, the record has SE_TABLE_RANGE_LIMIT and the
     * distance from GetDistanceFromOffsetVolume is greater than the record's range (name
     * inferred). */
    bool IsOutOfRange();
    /* With SE_OPTION_POSITION and a position: copies the position and lets the volume follow it,
     * the pan too unless the record has SE_TABLE_NO_PAN, and the pitch with SE_OPTION_PITCH (name
     * inferred). */
    void InitPosition(u16 option, const Vector3 *position);
    /* Sets the count of a new sound (name inferred). count 0 stands for the record's, or for 120
     * when that is 0 as well. With SE_OPTION_RESTART the sound starts again at its end. */
    void InitCount(u16 option, s16 count);
    /* Lets Exec start the sound and stop it at the end of the count (name inferred). */
    void RequestStart();
    /* Sets the slot up for a new sound: id with its record entry and the priority. entry must be a
     * live record: it is read without a null test (USA 0x801D97AC). */
    void SetParameterForNew(u16 id, SE_TABLE *entry, u8 priority);
    /* Splits the handle into the player and the channel that the manager's sound functions take:
     * above 0x26, m_handle - 0x23 and 0, otherwise its high and its low four bits. Original
     * behaviour: 0x26, the first slot for sequences, still counts as one of the others and gets
     * player 2 and channel 6, in Sonic Heroes too. */
    void GetMidiInfoFromHandle(s8 *player, s8 *channel);
    /* Stores handle unless it is negative, and clears the rest of the slot (m_bank and m_number to
     * -1). */
    void ResetParameter(s8 handle);
    /* Clears the slot and leaves m_handle unset. AudioManager::Initialize creates the 43 slots. */
    IsndCallSE();
    /* Empty (the copy at USA 0x801D681C in Game/AudioManagerTask.cpp). */
    ~IsndCallSE() {}
    /* Whether there is a record and it has flag set. Matching workaround: an inferred inline member
     * (name inferred). AudioManager::GetOptionFromTable builds the result as a byte before it tests
     * it (USA (GUPE8P) 0x801D5298 to 0x801D52B4), and so does the PS2 release (SLUS-21261, 0x302BB0
     * to 0x302BD0). AudioManager::Play still calls AudioManager::GetOptionFromTable (0x801D5550 and
     * 0x801D55C4), which the compiler would expand if it contained no call that could be expanded
     * as well. Revisit when a release with a copy turns up. */
    bool HasEntryFlag(u8 flag) const {
        return m_entry != 0 && (m_entry->flags & flag) != 0;
    }

    /* The bit of m_state that Exec sets when the sound starts (name inferred). */
    static const u32 s_startedState;

    /* 0x00 */ s8 m_handle; /* the index of the slot; see GetMidiInfoFromHandle */
    /* 0x01 */ s8 m_bank;   /* the record's bank and number */
    /* 0x02 */ s8 m_number;
    /* 0x03 */ u8 m_priority;
    /* 0x04 */ s8 m_pan;           /* see GetOffsetPan */
    /* 0x05 */ s8 m_rear;          /* see GetOffsetPan */
    /* 0x06 */ s8 m_currentVolume; /* the volume passed on last, without the record's percentage */
    /* 0x07 */ s8 m_volume;        /* the volume without distance */
    /* 0x08 */ s8 m_maxVolume;
    /* 0x09 */ u8 m_state; /* s_startedState is set when the sound starts; a restart stores 0x1F */
    /* 0x0A */ s16 m_pitch;
    /* 0x0C */ s16 m_count;      /* the frames left */
    /* 0x0E */ s16 m_startCount; /* the frames of a restart */
    /* 0x10 */ u16 m_playCount;  /* the frames since the first start */
    /* 0x12 */ u16 m_id;
    /* 0x14 */ u32 m_flags; /* IsndCallSEFlag */
    /* The key that the caller gave, not a typed object: AudioManager::GetAlreadyCall compares it to
     * find the sound that a caller already has. */
    /* 0x18 */ const void *m_owner;
    /* 0x1C */ Vector3 m_position;
    /* 0x28 */ float m_range;    /* SE_TABLE's GetRange */
    /* 0x2C */ float m_distance; /* the last distance to player 0 (GetOffsetPitch) */
    /* The record, or null while the slot is free. It is borrowed from its group of the audio
     * tables and valid while the group stays loaded (see AudioTableUnit::ReleaseTable). Of this
     * class's functions only HasEntryFlag and IsOutOfRange test it for null; the other readers need
     * a live record (USA addresses of the reads): Exec when the sound starts (0x801D8A78) and while
     * it counts down, with a position (0x801D8C14, 0x801D8CB4) or a changed volume (0x801D8D00);
     * InitPosition with SE_OPTION_POSITION and a position (0x801D96D4); RenewCount and InitCount
     * with count 0 (0x801D95B0, 0x801D9720). */
    /* 0x30 */ SE_TABLE *m_entry;
};
CHECK_SIZEOF(IsndCallSE, 0x34);

/* Returns the distance from position to player 0, or to the nearer of players 0 and 1 while
 * g_gameState.currentStage.isTwoPlayer is set (9999999 for a player that is not there); 0 when
 * player 0 is not there while that byte is clear. position must be valid whenever a player is
 * there: the subtraction for each player found reads it without a null test (the calls at USA
 * 0x801D9A14, 0x801D9AAC and 0x801D9B5C). Sonic Heroes has this function and GetRange as static
 * functions of its class IsndSE, whose other functions are here in the audio manager. */
float GetDistanceFromOffsetVolume(const Vector3 *position);
/* Returns the distance up to which the sound of a record is heard: 100 times its range, or 400 when
 * that is 0. */
float GetRange(const SE_TABLE *entry);

#endif
