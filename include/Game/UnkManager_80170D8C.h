#ifndef GAME_UNKMANAGER_80170D8C_H
#define GAME_UNKMANAGER_80170D8C_H

#include <dolphin/types.h>
#include "rw/rwcore.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/Singleton.h"
#include "layout_check.h"

/* An entry of the event script (placeholder name): 0x80 bytes, of which fn_80173ED0 swaps the
 * words at 0x0 to 0x10 and 0x34 to 0x40 and leaves the 0x20 bytes at 0x14 as they are. */
struct UnkScriptEntry_80173ED0 {
    /* 0x00 */ s32 field_0x0;
    /* 0x04 */ s32 field_0x4;
    /* 0x08 */ s32 field_0x8;
    /* 0x0C */ s32 field_0xC;
    /* 0x10 */ s32 field_0x10;
    /* The name of a song to play (see fn_80173CD4). */
    /* 0x14 */ char field_0x14[0x20];
    /* 0x34 */ s32 field_0x34;
    /* 0x38 */ s32 field_0x38;
    /* 0x3C */ s32 field_0x3C;
    /* 0x40 */ s32 field_0x40;
    /* The far plane to set when greater than 1. */
    /* 0x44 */ s32 field_0x44;
    /* 0x48 */ u8 field_0x48[0x80 - 0x48];
};
CHECK_SIZEOF(UnkScriptEntry_80173ED0, 0x80);

/* The event script that the word at 0x8 of UnkManager_80170D8C points to, as loaded from
 * event/event%04d.scr (placeholder name). After 0x188 bytes of header come field_0x4 entries.
 * The .CEN reader copies three floats from field_0x8 plus 0xC times an index, or from field_0x8
 * itself when the index is negative. The RwV3d type is inferred from that member-by-member copy;
 * the 0x180 bytes fn_80173ED0 swaps as words make 32 of them. */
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
    UnkManager_80170D8C();
    /* Releases the script (fn_8017409C). */
    ~UnkManager_80170D8C();
    /* Clears field_0x4 and the fog flag, restores the camera's far plane and frees the loaded
     * script; returns whether there was one (behaviour from the body). */
    bool fn_8017409C();
    /* Queues the current event's script (event/event%04d.scr of lbl_805EF2A0) for loading with
     * fn_80173FA8 as the callback, raising the camera's far plane to 30000 and setting the fog
     * flag meanwhile; returns whether the request was queued, which it also stores in
     * field_0x4 (behaviour from the body). */
    bool fn_8017411C();
    /* Runs the first script entry whose frame lies in (previous, current]: shows its hint,
     * plays its sound effect, voice and song, starts its scene effect and fade, and sets its far
     * plane. Returns false only while the script is not loaded (behaviour from the body).
     * sceneNumber is not read: the scene update passes its scene number (0x80171290 in the USA
     * release, GUPE8P), which is how the parameter is known. */
    bool fn_80173CD4(int sceneNumber, float current, float previous);
    /* Shows hint message id when the hint manager accepts messages; returns 0. */
    int fn_80173C70(int id);

    /* 0x00 */ u8 field_0x0[0x4];
    /* Whether the script request was queued: fn_8017411C stores 1 or 0, fn_8017409C clears it. */
    /* 0x04 */ s32 field_0x4;
    /* The loaded script, freed with fn_80049B34. */
    /* 0x08 */ UnkPoints_80170D8C *field_0x8;
    /* The camera's far plane before fn_8017411C raised it. */
    /* 0x0C */ float field_0xC;
    /* The script's path, which the file request points to. */
    /* 0x10 */ char field_0x10[0x24];
};
/* The next object starts 0x34 bytes later in the USA release (0x805801D4 to 0x80580208). */
CHECK_SIZEOF(UnkManager_80170D8C, 0x34);

/* The object's accessor (USA 0x80170D8C, a weak copy in the event scene code): constructs the
 * object on first use. */
typedef Sonicteam::System::Singleton<UnkManager_80170D8C,
                                     Sonicteam::System::CreateStatic<UnkManager_80170D8C> >
    UnkManagerSingleton_80170D8C;

/* Event objects defined in TPjsEventActionScene.cpp (placeholder names; the scene code also reads
 * and writes them). The RwV3d type of the three vectors is inferred: the .CEN reader
 * copies and adds them member by member, and the event code passes lbl_80580218 to fn_804875B0
 * as its translation (0x8016FDE4). */
/* The position that UnkCenFile_80329514::Update adds the key position to. */
extern RwV3d lbl_80580218;
/* The position of the key that Update found, or zero when the file has no keys. */
extern RwV3d lbl_80580224;
/* The sum of the two. Its type is Fn8040Vector3 because the event scene code passes it to
 * fn_804173A8 as a motion position (0x8016FBB8 in the USA release, GUPE8P). The next object starts 0x10 bytes after it in all three releases (at
 * 0x80580240 in the USA release, GUPE8P); Update writes its first 0xC bytes, and the use of the
 * last four is not known. Its empty default constructor also gives TPjsEventActionScene.cpp the
 * empty static initializer the original registers in .ctors. */
extern Fn8040Vector3 lbl_80580230;
/* Update compares it with 950, 970, 972, 974, 976 and 978 (meaning unknown). */
extern int lbl_805EF2A0;
/* The index of the position that Update takes from the manager's record; Update uses the first
 * position when it is negative. */
extern int lbl_805EF2A4;
/* The index of the key that Update found. */
extern int lbl_805EF2B8;

#endif
