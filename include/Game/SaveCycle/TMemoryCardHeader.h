#ifndef GAME_SAVECYCLE_TMEMORYCARDHEADER_H
#define GAME_SAVECYCLE_TMEMORYCARDHEADER_H

#include "layout_check.h"
#include <dolphin/types.h>

/* TMemoryCardHeader: the comment, banner and icon block at the start of a memory-card file. The
 * class name and the method names Create, GetHeaderSize and MakeHeader come from an unstripped PS2
 * binary of Sonic Heroes, where TMemoryCardCtrl holds TMemoryCardHeader * at the same offset
 * (0x2C), calls GetHeaderSize for the 32-byte-aligned header size at 0xD0 and calls MakeHeader
 * before creating or writing the save file, and TMemoryCardDrive takes TMemoryCardHeader * in its
 * create and write requests. The four GameCube CARDStat getters (GetBannerFormat, GetIconFormat,
 * GetIconSpeed and GetIconAnim) and the member names are inferred from this class and its callers.
 * The block holds the title and the comment in 32-byte fields (strncpy leaves a 32-character text
 * without a terminator), then the banner (a C8 texture and its palette, or an RGB5A3 texture),
 * then the icons (C8 textures and one palette, or RGB5A3 textures). */
class TMemoryCardHeader {
  public:
    /* Icon animation modes passed as iconAnim (names inferred from GetIconAnim and
     * TMemoryCardCtrl::CreateHeader; other values also loop). */
    enum IconAnim { ICON_ANIM_LOOP = 0, ICON_ANIM_BOUNCE = 1 };

    /* Icon animation speeds passed as iconSpeed (names inferred from GetIconSpeed and
     * TMemoryCardCtrl::CreateHeader; other values select CARD_STAT_SPEED_SLOW). */
    enum IconSpeed { ICON_SPEED_FAST = 0, ICON_SPEED_MIDDLE = 1 };

    /* Allocates the object and constructs it, or returns null when the allocation fails. */
    static TMemoryCardHeader *Create(void *banner, void *bannerPalette, void *icons,
                                     void *iconPalette, int iconCount, int iconAnim, int iconSpeed,
                                     const char *title, const char *comment);
    /* A null banner means none; a null palette means an RGB5A3 texture. Without icons the block
     * gets one generated icon. ICON_ANIM_BOUNCE bounces the animation (ICON_ANIM_LOOP and other
     * values loop); ICON_SPEED_FAST, ICON_SPEED_MIDDLE and other values select the fast, middle
     * and slow speeds. */
    TMemoryCardHeader(void *banner, void *bannerPalette, void *icons, void *iconPalette,
                      int iconCount, int iconAnim, int iconSpeed, const char *title,
                      const char *comment);
    /* Frees the title and comment block. */
    ~TMemoryCardHeader();

    /* Writes the block to buffer and returns its size. */
    u32 MakeHeader(void *buffer);
    /* Returns the size of the block. */
    u32 GetHeaderSize() const;
    /* Return the CARDStat animation, icon speed, icon format and banner format values. */
    int GetIconAnim() const;
    int GetIconSpeed() const;
    int GetIconFormat() const;
    int GetBannerFormat() const;

    /* 0x00 */ u32 m_headerSize;
    /* The title and the comment, 32 characters each. */
    /* 0x04 */ char *m_text;
    /* 0x08 */ void *m_banner;
    /* 0x0C */ void *m_bannerPalette;
    /* 0x10 */ void *m_icons;
    /* 0x14 */ void *m_iconPalette;
    /* The offsets of the comment, the banner (passed to CARDSetIconAddress) and the icons (stored
     * in the constructor; unread) in the block. */
    /* 0x18 */ u32 m_commentOffset;
    /* 0x1C */ u32 m_bannerOffset;
    /* 0x20 */ u32 m_iconOffset;
    /* 0x24 */ int m_iconCount;
    /* 0x28 */ int m_iconAnim;
    /* 0x2C */ int m_iconSpeed;
};
CHECK_SIZEOF(TMemoryCardHeader, 0x30);

#endif
