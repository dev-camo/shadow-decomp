#ifndef GAME_FN_8003A840_H
#define GAME_FN_8003A840_H

#include <dolphin/types.h>
#include "layout_check.h"

struct RpWorld;
class LandDispManager;

/* The object that fn_8003A840 returns (placeholder name; the original class is unknown). Only the
 * bytes at 0x1809 and 0x180A are mapped; the size is unknown. */
class UnkManager_8003A840 {
  public:
    /* 0x0000 */ u8 field_0x0[0x1809];
    /* TFogSet sets it to 1 when it applies a fog colour and clears it when no fog applies and
     * when it is constructed or destroyed (meaning unknown). */
    /* 0x1809 */ u8 field_0x1809;
    /* TPauseManager sets it when the pause opens and clears it when the pause ends (meaning
     * unknown). */
    /* 0x180A */ u8 field_0x180A;
    /* 0x180B */ u8 field_0x180B[0x1810 - 0x180B];
    /* Set to 1 by StageAction::EndAction::EndAction (meaning unknown). */
    /* 0x1810 */ u8 field_0x1810;

  private:
    /* Reconstruction safeguard: this is a partial view of an object that fn_8003A840 owns, whose
     * construction, copying and destruction are not recovered. */
    UnkManager_8003A840();
    UnkManager_8003A840(const UnkManager_8003A840 &);
    UnkManager_8003A840 &operator=(const UnkManager_8003A840 &);
    ~UnkManager_8003A840();
};
/* Checks only the mapped prefix, not the object's size. */
CHECK_SIZEOF(UnkManager_8003A840, 0x1811);

/* The original world table has fifteen records with a 0x18 stride. */
struct UnkWorldEntry_8051D208 {
    /* 0x00 */ const char *field_0x0;
    /* 0x04 */ const char *field_0x4;
    /* 0x08 */ u32 field_0x8;
    /* 0x0C */ u32 field_0xC;
    /* 0x10 */ RpWorld *world;
    /* 0x14 */ LandDispManager *field_0x14;
};
CHECK_SIZEOF(UnkWorldEntry_8051D208, 0x18);

extern UnkWorldEntry_8051D208 lbl_8051D208[15];

extern "C" {
UnkManager_8003A840 *fn_8003A840();
/* When world is not null: if bit 0x1 of flags is set, sets rpWORLDNORMALS and rpWORLDLIGHT in the
 * world's flags and passes the render manager singleton's object and world to fn_80047DFC; otherwise clears the two
 * flags and passes that object and null. Then sets further render state for other bits of flags
 * (behaviour from the start of its body). */
void fn_80046D58(UnkManager_8003A840 *manager, u32 flags, RpWorld *world);
/* The original getter does not inspect the manager argument or bound the index. */
inline RpWorld *fn_800593D0(UnkManager_8003A840 *, int index) {
    return lbl_8051D208[index].world;
}
}

#endif
