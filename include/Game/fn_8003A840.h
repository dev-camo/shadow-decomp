#ifndef GAME_FN_8003A840_H
#define GAME_FN_8003A840_H

#include <dolphin/types.h>
#include "layout_check.h"

struct RpWorld;
class LandDispManager;

/* The object that fn_8003A840 returns (placeholder name; the original class is unknown). Only the
 * bytes at 0x1809 and 0x180A are mapped; the size is unknown. */
struct UnkBlockFile_8003AB68;
struct UnkBlockPart_8003A540;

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
    /* 0x1811 */ u8 field_0x1811[0x1818 - 0x1811];

    /* Out of line (USA (GUPE8P) 0x800475F0 and 0x800474B4); fn_8003A840 constructs the one
     * instance and registers its destructor. */
    UnkManager_8003A840();
    ~UnkManager_8003A840();

  private:
    /* Reconstruction safeguard: copying is not recovered. */
    UnkManager_8003A840(const UnkManager_8003A840 &);
    UnkManager_8003A840 &operator=(const UnkManager_8003A840 &);
};
/* The size of the instance in Game/TBlockManage.cpp's .bss. */
CHECK_SIZEOF(UnkManager_8003A840, 0x1818);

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

/* The pointer fn_8003A840 caches (placeholder name; defined with the data of an earlier file, USA
 * (GUPE8P) 0x805EDFBC). */
extern UnkManager_8003A840 *lbl_805EDFBC;

extern "C" {
/* Returns the manager, which CreateStatic<UnkManager_8003A840>::Create (Game/Singleton.h)
 * constructs on the first call. */
UnkManager_8003A840 *fn_8003A840(void);
/* Creates the part of block index of data (behaviour inferred from TBlockManage's use; the
 * parameter types are inferred). */
UnkBlockPart_8003A540 *fn_800462C4(UnkManager_8003A840 *manager, UnkBlockFile_8003AB68 *data,
                                   s32 index);
/* Frees part (inferred, as for fn_800462C4). */
void fn_80047380(UnkManager_8003A840 *manager, UnkBlockPart_8003A540 *part);
/* Frees what the manager loaded for the blocks (inferred from TBlockManage's and
 * StageAction::GoalAction's use). */
void fn_80047310(UnkManager_8003A840 *manager);
/* Loads the block textures from path (inferred; TBlockManage passes 0 as the third argument). */
void fn_80046B8C(UnkManager_8003A840 *manager, const char *path, int arg2);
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
