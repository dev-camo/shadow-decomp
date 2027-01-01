#ifndef GAME_SOUND_AUDIOMANAGER_H
#define GAME_SOUND_AUDIOMANAGER_H

#include "Game/Sound/IsndCallSE.h"
#include "Game/System/Singleton.h"
#include "Game/System/BitSet.h"
#include "Game/Math/Geometry.h"
#include "Game/Stage/StageId.h"
#include <dolphin/types.h>
#include "layout_check.h"

class IAudio;

/* The game's sound: the slots that play sound effects, the tables with the records of the effects,
 * the back end that both work with, and one place to call for music, jingles and voices, which
 * IsndADX streams. Its task is AudioManagerTask.
 *
 * Bits 12 to 15 of a sound ID select the group of its record (AudioTableUnit::GetTblNumFromID).
 * Group 0xE holds the system sounds, some of which play while the others are paused or muted.
 *
 * The class has no RTTI; its name is inferred from the name of its task. In Sonic Heroes a class
 * IsndSE has most of its functions, and an unstripped PS2 binary of that game gives the names
 * SetStageSE, EndStageSE, ResetSE, isPauseTone, isGoalTone, Exec, CreateNewCall, GetAlreadyCall,
 * GetNewHandleNum, Play, PlayRing, GetOptionFromTable, SetPause, ReleasePause, ChangeSoundMode and
 * StopAll. The other names are inferred, those of the members and parameters too. */
class AudioManager : public Sonicteam::System::Singleton<AudioManager> {
  public:
    /* How the slots are used. The slots between the two parts are not given out, but see
     * m_nextSequenceSlot. */
    enum Slots {
        SLOT_COUNT = 43,
        SINGLE_SLOT_COUNT = 32,  /* the first slots play single sounds */
        FIRST_SEQUENCE_SLOT = 38 /* the last ones play whole sequences (SE_TABLE_SEQUENCE) */
    };

    /* What a pause stops. PAUSE_ALL is never used. */
    enum PauseMode {
        PAUSE_NONE,
        PAUSE_GAME, /* the sounds of SEID_ON_PAUSE keep playing */
        PAUSE_ALL
    };

    /* Whether StageAction::EventAction mutes the sound effects: ON while EventControl has a
     * manager, which is during an event scene, and OFF otherwise. An enumeration in the original
     * too: the GameCube releases keep the value in a word and the PS2 release (SLUS-21261) in a
     * single byte (0x4CF08C). The names are inferred. */
    enum EventMute { EVENT_MUTE_ON, EVENT_MUTE_OFF };

    /* The bits of m_flags. */
    enum Flag {
        FLAG_PAUSE, /* only the sounds of SEID_ON_PAUSE may play */
        FLAG_MUTE   /* only the sounds of SEID_ON_GOAL may start */
    };

    /* Leaves m_slots, m_table, m_pauseMode and m_ringDelay unset. */
    AudioManager();
    ~AudioManager();

    /* Creates the back end (an AudioGCN) and the slots, resets both and initialises the streams. */
    void Initialize();
    /* Deletes the slots and the back end and ends the streams. */
    void Finalize();
    /* Loads the sounds that every stage uses into the back end and into new tables, then resets
     * the back end and the slots. */
    void LoadCommonSE();
    /* Frees what LoadCommonSE loaded. The slots keep the pointers to their records, so the sounds
     * have to be stopped before. EndStageSE has to come first as well: the group of the stage is
     * not freed here. */
    void ReleaseCommonSE();
    void CreateADXTask();
    void DestroyADXTask();
    /* Stops all sound effects and loads those of a stage, unless stage is Stage::None. The music
     * stops too unless keepBgm is set. */
    void SetStageSE(Stage::Id stage, int stageNumber, bool keepBgm);
    /* Stops all sound effects and frees those of the stage. The music stops too unless keepBgm is
     * set. */
    void EndStageSE(bool keepBgm);
    /* Resets the back end and every slot, which gets its index as its handle.
     * Matching workaround: the function is inferred. No release of this game has a copy of it; in
     * Sonic Heroes a function of this name does the same and also calls StopAll. With its
     * statements written out in the four functions that call it (Initialize, LoadCommonSE,
     * SetStageSE and EndStageSE) each of them differs in one instruction: the loop counter is set
     * to 0 instead of copied from the register that holds a 0 already. Revisit when a copy of it
     * turns up. */
    void ResetSE();
    /* Whether a sound may play during a pause: every sound while there is none, then those of
     * SEID_ON_PAUSE. The compiler expands this function and the next one at every use. The North
     * American Xbox release still has both (0x25B860 and 0x25B8A0). */
    bool isPauseTone(const u16 id);
    /* Whether a sound may start: every sound, or with FLAG_MUTE those of SEID_ON_GOAL. */
    bool isGoalTone(const u16 id);

    /* The frame update of the ring's delay, the slots and the streams. */
    void Update(float dt);
    /* Updates the slots that play a sound. In a pause that is only SEID_ON_PAUSE's sounds, or none
     * in PAUSE_ALL. With FLAG_MUTE the count of a sound that is not one of SEID_ON_GOAL is cut to
     * 10 frames. */
    void Exec();

    /* These pass their arguments on to the back end when there is one. The slots call them with
     * the player and the channel of their voice (IsndCallSE::GetMidiInfoFromHandle). */
    void PlayVoice(s8 bank, s8 number, u8 priority, s8 player, s8 channel, float range);
    void StopVoice(s8 player, s8 channel);
    void SetVoicePan(s8 pan, s8 player, s8 channel);
    void SetVoiceRear(s8 rear, s8 player, s8 channel);
    void SetVoiceVolume(s8 volume, s8 player, s8 channel);
    void SetVoicePitch(s16 pitch, s8 player, s8 channel);
    void ResetVoicePan(s8 player, s8 channel);
    void SetVoiceTone(s8 player, s8 channel, s8 bank, s8 number);

    /* Gives a new sound a slot and returns it, or null when there is no record for id, when the
     * sound may not start (isGoalTone), when position is beyond the range of a record that has
     * SE_TABLE_RANGE_LIMIT or when no slot is free for the priority. The caller starts the sound
     * with IsndCallSE::RequestStart. */
    IsndCallSE *CreateNewCall(u16 id, u8 priority, const Vector3 *position);
    /* The same for a sound whose record is known. The compiler expands it in the function above;
     * the North American Xbox release still has it (0x25BE40). */
    IsndCallSE *CreateNewCall(u16 id, SE_TABLE *entry, u8 priority, const Vector3 *position);
    /* Returns the slot that plays id for owner, or null, also when id may not start
     * (isGoalTone). */
    IsndCallSE *GetAlreadyCall(const u16 id, const void *owner);
    /* Chooses a slot for a record and returns its index, or -1: a free slot, or else one whose
     * sound has a lower or the same priority. For a single sound it also stops the slot's voice. */
    s8 GetNewHandleNum(SE_TABLE *entry, u8 priority);

    /* The three ways to play a sound effect. They return false when id is 0xFFFF or when
     * CreateNewCall gives no slot.
     *
     * owner is a key, not an object: most callers pass this or 0. The second and the third function
     * start no other sound when id plays already for the same owner that is not 0 (GetAlreadyCall).
     * They return true then; the sound that plays gets the new position and, unless it is out of
     * range, a new count (IsndCallSE::RenewCount). The first function always starts a new sound.
     *
     * option is a set of SEOption bits. SE_OPTION_TABLE counts only for the second function, which
     * adds the options that the record asks for.
     *
     * volume has no effect on a new sound, since IsndCallSE::Exec stores the volume again when it
     * starts the sound. The third function also stores it in a sound that plays already
     * (m_currentVolume), even out of range. count is the length in frames, or 0 for the one of the
     * record. */
    bool Play(u16 id, s8 volume, const void *owner);
    bool Play(u16 id, const Vector3 *position, const void *owner, u16 option);
    bool Play(u16 id, const Vector3 *position, const void *owner, const u16 option, const s8 volume,
              const s16 count);
    /* Plays the sound of a ring, to the left and the right in turn, but not within 1/30 of a second
     * after the last one. */
    bool PlayRing();
    /* With SE_OPTION_TABLE in option, adds the options that the slot's record asks for. */
    void GetOptionFromTable(IsndCallSE *sound, u16 *option);

    /* The streams (see the functions of IsndADX). */
    void PlayBGM(const char *name);
    void StopBGM();
    void PauseADX();
    void ReleaseADX();
    const char *GetBGMFileName();
    void PlaySerif(int fid, int level, int id);
    void StopSerif(int fid);
    void StopAllSerif();
    void PlayJingle(const char *name);
    void StopJingle();
    void PlaySubBGM(const char *name);
    void StopSubBGM();

    /* Pauses the sound effects, except those of SEID_ON_PAUSE unless mode is PAUSE_ALL. The back
     * end has to exist when a slot plays a sound, here and in ReleasePause. */
    void SetPause(PauseMode mode);
    /* Lets the paused sound effects go on. */
    void ReleasePause();
    /* Mutes the sound effects, except those of SEID_ON_GOAL. */
    void SetMute();
    void ReleaseMute();
    /* Do the same for StageAction::EventAction when mute is EVENT_MUTE_ON; with any other value
     * they do nothing. */
    void SetMuteForEvent(EventMute mute);
    void ReleaseMuteForEvent(EventMute mute);
    /* Stops all sounds and changes the output of the back end and the streams to a SoundMode. */
    void ChangeSoundMode(int mode);
    /* Stops all sound effects and sets m_pauseMode to PAUSE_NONE. FLAG_PAUSE stays as it is. */
    void StopAll();
    void SetBGMVolume(int volume);
    void ResetBGMVolume();

    /* 0x00 */ IAudio *m_audio; /* the back end, or null before Initialize and after Finalize */
    /* SLOT_COUNT slots, from Initialize to Finalize. Of the functions that use them only Finalize
     * tests the pointer. */
    /* 0x04 */ IsndCallSE *m_slots;
    /* 0x08 */ AudioTableUnit *m_table; /* from LoadCommonSE to ReleaseCommonSE */
    /* The slots that GetNewHandleNum tries first in the two parts. Original behaviour: the
     * constructor sets both to 0, so sequences get slots from 0 on until the first StopAll sets
     * m_nextSequenceSlot to FIRST_SEQUENCE_SLOT. */
    /* 0x0C */ s8 m_nextSlot;
    /* 0x0D */ s8 m_nextSequenceSlot;
    /* 0x10 */ PauseMode m_pauseMode;
    /* 0x14 */ BitSet32 m_flags;
    /* 0x18 */ float m_ringDelay; /* the seconds until PlayRing plays its sound again */
};
CHECK_SIZEOF_GC(AudioManager, 0x1C);

#endif
