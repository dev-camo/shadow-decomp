#ifndef GAME_STAGE_FOGDATA_H
#define GAME_STAGE_FOGDATA_H

#include "Game/System/Singleton.h"
#include "rw/rwcore.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The camera's clip planes and the fog for some blocks of a stage, as the stage's fog file holds
 * them (the names of the record and its members are inferred). */
struct FogRecord {
    /* One bit for each of the first 128 blocks. The record applies while the position of the block
     * manager is in one of these blocks (TFogSet::GetActiveRecords). */
    /* 0x00 */ u32 blockMask[4];
    /* 0x10 */ float nearPlane;
    /* 0x14 */ float farPlane;
    /* rwFOGTYPENAFOGTYPE for no fog or rwFOGTYPELINEAR. The type is inferred: the value is a word
     * in the PS2 release (SLUS-21261, 0x3085EC) as well, like RenderWare's enumerations there and
     * unlike most of the game's own. */
    /* 0x18 */ RwFogType fogType;
    /* The distance at which the fog begins. */
    /* 0x1C */ float fogPlane;
    /* The distance at which the fog is complete; FogDataCallback replaces a value below 1 with
     * farPlane. TFogSet uses it only in the PS2 release (0x308614). In the GameCube releases the
     * fog is complete at the far plane. */
    /* 0x20 */ float fogFarPlane;
    /* The colour of the fog. */
    /* 0x24 */ u8 red;
    /* 0x25 */ u8 green;
    /* 0x26 */ u8 blue;
    /* 0x27 */ u8 field_0x27; /* unread; 0 in every fog file on the disc */
};
CHECK_SIZEOF(FogRecord, 0x28);

/* Loads the fog file of the stage, for example "stg0100/stg0100.fog", and keeps its records for
 * TFogSet (class, method and member names are inferred; the class has no RTTI). */
class FogData : public Sonicteam::System::Singleton<FogData> {
  public:
    /* The number of records in a fog file. */
    enum { RECORD_MAX = 24 };

    /* m_state values. An enumeration in the original too: the value is a word in the GameCube
     * releases (USA (GUPE8P) 0x8016A350) and a single byte in the PS2 release (SLUS-21261,
     * 0x308140), as the enumerations of the two compilers are. The names are inferred. */
    enum State {
        STATE_NONE = 0,    /* no records */
        STATE_LOADING = 1, /* the request for the file is queued */
        STATE_LOADED = 2   /* m_data has the records */
    };

    /* Frees the records and requests the fog file of the current stage. Also clears m_isSuspended.
     * Returns whether the request is queued; while an earlier one still is, it does nothing and
     * returns false. */
    bool Load();
    /* Frees the records. */
    void Unload();
    /* Writes the path of the current stage's fog file to m_path. */
    void FormatPath();

    /* 0x00 */ State m_state;
    /* 0x04 */ FogRecord *m_data;
    /* While it is set, TFogSet leaves the camera and the fog alone. It is set from the request for
     * an event's script until the script is freed (PjsEventScript); the script sets the camera's
     * far plane itself. */
    /* 0x08 */ bool m_isSuspended;
    /* The length is inferred. In the North American Xbox release the flag that says whether the
     * static object is constructed stands 0x2C behind the object's start (0x549788 and 0x54975C),
     * so there is room for 32 to 35 characters. */
    /* 0x09 */ char m_path[32];

  private:
    /* Sets only m_state. m_data keeps the zero of the static object's memory, which Unload relies
     * on, so nothing but CreateStatic::Create may construct one. */
    FogData();
    friend class Sonicteam::System::CreateStatic<FogData>;

    /* Reconstruction safeguard: a copy would free the same records twice. */
    FogData(const FogData &);
    FogData &operator=(const FogData &);
};
CHECK_SIZEOF(FogData, 0x2C);

#endif
