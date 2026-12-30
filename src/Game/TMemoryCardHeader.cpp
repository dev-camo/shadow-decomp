/* TMemoryCardHeader: the comment, banner and icon block of a memory-card file. The access object's
 * step function at USA (GUPE8P) 0x8029A5C0 calls the four small CARDStat getters
 * (GetBannerFormat, GetIconSpeed, GetIconFormat and GetIconAnim, at 0x8029A61C, 0x8029A640,
 * 0x8029A658 and 0x8029A6C0), which the compiler would expand if they were in the same file.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/TMemoryCardHeader.h"
#include <cstring>
#include <dolphin/card.h>

TMemoryCardHeader *TMemoryCardHeader::Create(void *banner, void *bannerPalette, void *icons,
                                             void *iconPalette, int iconCount, int iconAnim,
                                             int iconSpeed, const char *title,
                                             const char *comment) {
    return new TMemoryCardHeader(banner, bannerPalette, icons, iconPalette, iconCount, iconAnim,
                                 iconSpeed, title, comment);
}

TMemoryCardHeader::TMemoryCardHeader(void *banner, void *bannerPalette, void *icons,
                                     void *iconPalette, int iconCount, int iconAnim, int iconSpeed,
                                     const char *title, const char *comment) {
    char *text;

    m_banner = banner;
    m_bannerPalette = bannerPalette;
    m_icons = icons;
    m_iconPalette = iconPalette;
    m_iconCount = iconCount;
    m_iconAnim = iconAnim;
    m_iconSpeed = iconSpeed;
    m_text = new char[64];
    memset(m_text, 0, 64);
    text = m_text;
    strncpy(text, title, 32);
    strncpy(text + 32, comment, 32);
    m_commentOffset = 0;
    m_headerSize = 64;
    m_bannerOffset = m_headerSize;
    if (m_banner != NULL) {
        if (m_bannerPalette == NULL) {
            m_headerSize += 0x1800;
        } else {
            m_headerSize += 0xC00 + 0x200;
        }
    }
    m_iconOffset = m_headerSize;
    if (m_iconCount <= 0 || m_icons == NULL) {
        m_iconCount = 1;
        m_icons = NULL;
        m_iconPalette = NULL;
    }
    if (m_iconCount > 8) {
        m_iconCount = 8;
    }
    if (m_iconPalette == NULL) {
        m_headerSize += m_iconCount * 0x800;
    } else {
        //! @bug The C8 icon size uses the iconCount argument, not the clamped count.
        m_headerSize += iconCount * 0x400 + 0x200;
    }
}

TMemoryCardHeader::~TMemoryCardHeader() {
    if (m_text != NULL) {
        delete[] m_text;
    }
}

u32 TMemoryCardHeader::GetHeaderSize() const {
    return m_headerSize;
}

u32 TMemoryCardHeader::MakeHeader(void *buffer) {
    u8 *dst = static_cast<u8 *>(buffer);

    memcpy(dst, m_text, 64);
    dst += 64;
    if (m_banner != NULL) {
        if (m_bannerPalette == NULL) {
            memcpy(dst, m_banner, 0x1800);
            dst += 0x1800;
        } else {
            memcpy(dst, m_banner, 0xC00);
            memcpy(dst + 0xC00, m_bannerPalette, 0x200);
            dst += 0xC00 + 0x200;
        }
    }
    if (m_icons == NULL) {
        /* One 32x32 RGB5A3 icon of descending colour values. */
        u16 *pixel = reinterpret_cast<u16 *>(dst);
        u16 color = 0xFFFF;
        int y;
        int x;

        for (y = 0; y < 32; y++) {
            for (x = 0; x < 32; x++) {
                *pixel++ = color--;
            }
        }
    } else if (m_iconPalette == NULL) {
        memcpy(dst, m_icons, m_iconCount * 0x800);
    } else {
        memcpy(dst, m_icons, m_iconCount * 0x400);
        //! @bug The palette is copied to dst + 1, over the icon data, instead of after it.
        memcpy(dst + 1, m_iconPalette, m_iconCount * 0x200);
    }
    return m_headerSize;
}

int TMemoryCardHeader::GetBannerFormat() const {
    if (m_banner == NULL) {
        return CARD_STAT_BANNER_NONE;
    }
    return m_bannerPalette == NULL ? CARD_STAT_BANNER_RGB5A3 : CARD_STAT_BANNER_C8;
}

int TMemoryCardHeader::GetIconFormat() const {
    return m_iconPalette == NULL ? CARD_STAT_ICON_RGB5A3 : CARD_STAT_ICON_C8;
}

int TMemoryCardHeader::GetIconSpeed() const {
    switch (m_iconSpeed) {
    default:
        return CARD_STAT_SPEED_SLOW;
    case ICON_SPEED_MIDDLE:
        return CARD_STAT_SPEED_MIDDLE;
    case ICON_SPEED_FAST:
        return CARD_STAT_SPEED_FAST;
    }
}

int TMemoryCardHeader::GetIconAnim() const {
    switch (m_iconAnim) {
    default:
        return CARD_STAT_ANIM_LOOP;
    case ICON_ANIM_BOUNCE:
        return CARD_STAT_ANIM_BOUNCE;
    }
}
