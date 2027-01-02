#ifndef GAME_EVENT_PJSEVENTSCRIPT_H
#define GAME_EVENT_PJSEVENTSCRIPT_H

#include <dolphin/types.h>
#include "rw/rwcore.h"
#include "Game/System/Singleton.h"
#include "layout_check.h"

struct FileRequest;

/* An entry of an event's script: what happens at one frame of the event. The names of the members
 * are inferred from what PjsEventScript::Update does with them. No entry of the 90 scripts on the
 * discs has a voice, a sound, a song or an effect. The type int is inferred too: Update tests the
 * voice and the sound and passes them on with one load each (USA (GUPE8P) 0x80173D70, 0x80173D94),
 * where this compiler loads an s32 twice. */
struct PjsEventScriptEntry {
    /* Not read. */
    /* 0x00 */ int field_0x0;
    /* 0x04 */ int frame;
    /* A message, a voice and a sound to play, -1 for none. */
    /* 0x08 */ int messageId;
    /* 0x0C */ int voiceId;
    /* 0x10 */ int soundId;
    /* The file name of a song to play, empty for none. */
    /* 0x14 */ char songFileName[0x20];
    /* The arguments of TPjsEventActionScene::SpawnFrameEffect. There is no effect unless the
     * frame's id is positive and startsEffect is not zero. */
    /* 0x34 */ int effectFrameId;
    /* 0x38 */ int startsEffect;
    /* 0x3C */ int effectId;
    /* The kind of fade to start (TPjsEventActionFade::Kind), 0 or -1 for none. */
    /* 0x40 */ int fadeKind;
    /* The distance of the camera's far clip plane in world units, set when greater than 1. */
    /* 0x44 */ int farPlane;
    /* 0x48 */ u8 field_0x48[0x80 - 0x48];
};
CHECK_SIZEOF(PjsEventScriptEntry, 0x80);

/* The script of an event, as in the file event/event%04d.scr (names inferred). */
struct PjsEventScriptData {
    /* 0x000 */ s32 eventId;
    /* 0x004 */ s32 entryCount;
    /* The place of the event in each of its scenes, by TPjsEventActionData::s_sceneId
     * (PjsEventCenter::Update). The type is inferred from the copy member by member, and the number
     * from the 0x180 bytes that SwapEventScript swaps as words. In the scripts on the discs the
     * places are zero, except for the last one, which can hold other words. */
    /* 0x008 */ RwV3d positions[32];
    /* The entries; the array is declared with one element because the count is in the file. */
    /* 0x188 */ PjsEventScriptEntry entries[1];
};
/* Checks the header and one entry, not the file's size. */
CHECK_SIZEOF(PjsEventScriptData, 0x208);

/* Swaps the words of a loaded script, which the file has in little-endian order (name inferred).
 * The PS2 has that order as well: in its releases the function is empty (SLUS-21261, 0x380E00). */
void SwapEventScript(PjsEventScriptData *script);

/* Loads the script of an event and runs its entries while the scenes play. Names inferred; the
 * class has no RTTI. "Script" is the original's own word: the North American Xbox release has the
 * messages "start of loading the script ... %s" (0x46E074, in Load) and "loading of the script
 * complete" (0x46E058, in OnLoaded), both in Japanese, and an unstripped PS2 binary of Sonic Heroes
 * has a class EventScript with the functions LoadScript, ReleaseScript and ScriptExec. */
class PjsEventScript {
  public:
    enum State {
        STATE_NONE = 0,
        /* Load has queued the request. */
        STATE_LOADING = 1,
        /* m_script is there. */
        STATE_LOADED = 2
    };

    PjsEventScript();
    /* Calls Release. */
    ~PjsEventScript();
    /* Frees the script, lets TFogSet go on (FogData::m_isSuspended) and restores the camera's far
     * plane; returns whether there was a script. */
    bool Release();
    /* Queues the script of event TPjsEventActionData::s_eventId for loading, raises the camera's
     * far plane to 30000 and holds TFogSet up (FogData::m_isSuspended) until Release; returns
     * whether the request was queued. */
    bool Load();
    /* Matching workaround: an inferred inline member (name inferred, as in the other parts of a
     * scene). The PS2 release (SLUS-21261) calls Instance() where it is used (see Singleton.h), in
     * TPjsEventActionScene::UpdateLoad (0x2FEF98). Revisit when a release with a copy turns up. */
    bool IsLoading() const {
        return m_state == STATE_LOADING;
    }
    /* Runs the first entry whose frame lies in (previousFrame, frame]: shows its message, plays its
     * voice, sound and song, starts its effect if startsEffect is set, starts its fade, and sets
     * its far plane. Returns false only while the script is not loaded. The scene passes its number
     * as sceneId (USA (GUPE8P) 0x801712AC), which is not read. const is inferred: the first load
     * through this stands above the register save (0x80173CE0), where this compiler puts it only
     * with a const this. */
    bool Update(int sceneId, float frame, float previousFrame) const;
    /* Queues message id (MessageManager::EntryMessage), but only while the messages are disabled,
     * as during an event: it enables them for the call. Returns false. const as in Update, which
     * calls it. The North American Xbox release returns a byte (0x229610). */
    bool EntryMessage(int id) const;
    /* The callback of the script's request: keeps the script and swaps it. */
    static void OnLoaded(FileRequest *request);

    /* Not used. One byte: in the PS2 release (SLUS-21261) m_state, a byte there, follows at offset
     * 1 (0x380E44). */
    /* 0x00 */ u8 field_0x0;
    /* 0x04 */ State m_state;
    /* The loaded script, freed with FreeMemory. */
    /* 0x08 */ PjsEventScriptData *m_script;
    /* The distance of the camera's far clip plane before Load raised it. */
    /* 0x0C */ float m_savedFarPlane;
    /* The script's path, which the file request points to. */
    /* 0x10 */ char m_path[0x24];
};
/* The next object starts 0x34 bytes later in USA (GUPE8P) (0x805801D4 to 0x80580208). */
CHECK_SIZEOF_GC(PjsEventScript, 0x34);

typedef Sonicteam::System::Singleton<PjsEventScript,
                                     Sonicteam::System::CreateStatic<PjsEventScript> >
    PjsEventScriptSingleton;

#endif
