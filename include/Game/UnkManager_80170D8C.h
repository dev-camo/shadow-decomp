#ifndef GAME_UNKMANAGER_80170D8C_H
#define GAME_UNKMANAGER_80170D8C_H

#include <dolphin/types.h>
#include "rw/rwcore.h"
#include "Game/Singleton.h"
#include "layout_check.h"

/* An entry of the event script (placeholder name): 0x80 bytes, of which fn_80173ED0 swaps the
 * words at 0x0 to 0x10 and 0x34 to 0x40 and leaves the 0x20 bytes at 0x14 as they are. The type
 * int is inferred: fn_80173CD4 tests the words at 0xC and 0x10 and passes them on with one load
 * each (USA (GUPE8P) 0x80173D70, 0x80173D94), where this compiler loads an s32 twice. */
struct UnkScriptEntry_80173ED0 {
    /* 0x00 */ int field_0x0;
    /* 0x04 */ int field_0x4;
    /* 0x08 */ int field_0x8;
    /* 0x0C */ int field_0xC;
    /* 0x10 */ int field_0x10;
    /* The name of a song to play (see fn_80173CD4). */
    /* 0x14 */ char field_0x14[0x20];
    /* 0x34 */ int field_0x34;
    /* 0x38 */ int field_0x38;
    /* 0x3C */ int field_0x3C;
    /* 0x40 */ int field_0x40;
    /* The distance of the camera's far clip plane in world units, set when greater than 1. */
    /* 0x44 */ int field_0x44;
    /* 0x48 */ u8 field_0x48[0x80 - 0x48];
};
CHECK_SIZEOF(UnkScriptEntry_80173ED0, 0x80);

/* The event script that the word at 0x8 of UnkManager_80170D8C points to, as loaded from
 * event/event%04d.scr (placeholder name). After 0x188 bytes of header come field_0x4 entries.
 * PjsEventCenter::Update copies three floats from field_0x8 plus 0xC times an index, or from
 * field_0x8 itself when the index is negative. The RwV3d type is inferred from that
 * member-by-member copy; the 0x180 bytes fn_80173ED0 swaps as words make 32 of them. */
struct UnkPoints_80170D8C {
    /* 0x000 */ s32 field_0x0;
    /* The number of entries. */
    /* 0x004 */ s32 field_0x4;
    /* 0x008 */ RwV3d field_0x8[32];
    /* The entries; the array is declared with one element because the count is in the file. */
    /* 0x188 */ UnkScriptEntry_80173ED0 field_0x188[1];
};
/* Checks the header and one entry, not the file's size. */
CHECK_SIZEOF(UnkPoints_80170D8C, 0x208);

/* The object that UnkManagerSingleton_80170D8C::Instance returns: a function-local static object
 * (at 0x805801D4 in the USA release, GUPE8P) that the accessor constructs on the first call
 * (constructor at USA 0x80174228) and caches in a static pointer (placeholder name; the original
 * class is unknown). */
class UnkManager_80170D8C {
  public:
    /* The state of the script (names inferred): the current cut of the event (inferred). */
    enum State {
        STATE_NONE = 0,
        /* Its request is queued (fn_8017411C). */
        STATE_LOADING = 1,
        /* It is at field_0x8 (fn_80173FA8). */
        STATE_LOADED = 2
    };

    UnkManager_80170D8C();
    /* Releases the script (fn_8017409C). */
    ~UnkManager_80170D8C();
    /* Clears the state, lets TFogSet go on (FogData::m_isSuspended), restores the camera's far
     * plane and frees the loaded script; returns whether there was one (behaviour from the
     * body). */
    bool fn_8017409C();
    /* Queues the current event's script (event/event%04d.scr) for loading with fn_80173FA8 as the
     * callback, raising the camera's far plane to 30000 and holding TFogSet up
     * (FogData::m_isSuspended) until fn_8017409C; returns whether the request was queued (behaviour
     * from the body). */
    bool fn_8017411C();
    /* Runs the first script entry whose frame lies in (previous, current]: shows its hint,
     * plays its sound effect, voice and song, starts its scene effect and fade, and sets its far
     * plane. Returns false only while the script is not loaded (behaviour from the body).
     * sceneNumber is not read: the scene update passes its scene number (0x801712AC in the USA
     * release, GUPE8P), which is how the parameter is known. const is inferred: the first load
     * through this stands above the register save (0x80173CE0), where this compiler puts it only
     * with a const this. */
    bool fn_80173CD4(int sceneNumber, float current, float previous) const;
    /* Shows hint message id when the hint manager accepts messages; returns false. const as in
     * fn_80173CD4, which calls it. The North American Xbox release returns a byte (0x229610). */
    bool fn_80173C70(int id) const;

    /* 0x00 */ u8 field_0x0[0x4];
    /* 0x04 */ State m_state;
    /* The loaded script, freed with FreeMemory. */
    /* 0x08 */ UnkPoints_80170D8C *field_0x8;
    /* The distance of the camera's far clip plane before fn_8017411C raised it. */
    /* 0x0C */ float field_0xC;
    /* The script's path, which the file request points to. */
    /* 0x10 */ char field_0x10[0x24];
};
/* The next object starts 0x34 bytes later in the USA release (0x805801D4 to 0x80580208). */
CHECK_SIZEOF(UnkManager_80170D8C, 0x34);

struct FileRequest;

extern "C" {
/* Swaps the words of the loaded script, which the file has in little-endian order (behaviour from
 * the body). */
void fn_80173ED0(UnkPoints_80170D8C *script);
/* The callback of the script's request: keeps the script and swaps it. */
void fn_80173FA8(FileRequest *request);
}

/* The object's accessor (USA 0x80170D8C, a weak copy in the event scene code): constructs the
 * object on first use. */
typedef Sonicteam::System::Singleton<UnkManager_80170D8C,
                                     Sonicteam::System::CreateStatic<UnkManager_80170D8C> >
    UnkManagerSingleton_80170D8C;

#endif
