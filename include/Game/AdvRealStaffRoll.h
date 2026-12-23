#ifndef GAME_ADVREALSTAFFROLL_H
#define GAME_ADVREALSTAFFROLL_H

#include <dolphin/types.h>
#include "Game/Render.h"
#include "Game/Task.h"
#include "Game/UnkFileManager_800371D8.h"
#include "layout_check.h"

class UnkStaffRollMovies_803437D8;
class UnkStaffRollText_80343DA4;

/* The file "stafroll/StafRoll.srd" (placeholder type names; member names inferred from the
 * loader at USA (GUPE8P) 0x80341CD4 and its readers). Offsets in the file are made absolute by
 * the loader. */

/* One line of a page: kind 1 draws the line in the second colour, kind 2 draws the SEGA logo
 * instead of text; (x, y) is relative to the page's text origin. text is not const: the original
 * loads the character in every pass of ReadHexPair's loop (USA (GUPE8P) 0x80342500), and through a
 * pointer to const the compiler loads it in front of the loop. */
struct UnkStaffRollLine_80341CD4 {
    /* 0x0 */ s32 kind;
    /* 0x4 */ s16 x;
    /* 0x6 */ s16 y;
    /* 0x8 */ char *text;
};
CHECK_SIZEOF(UnkStaffRollLine_80341CD4, 0xC);

/* One page of lines; layout (0 to 4) selects the screen positions of the movie and the text. */
struct UnkStaffRollPage_80341CD4 {
    /* 0x0 */ s32 layout;
    /* 0x4 */ u32 lineCount;
    /* 0x8 */ UnkStaffRollLine_80341CD4 *lines;
};
CHECK_SIZEOF(UnkStaffRollPage_80341CD4, 0xC);

/* The rectangle of a character in the font texture, in texels. */
struct UnkStaffRollGlyph_80341CD4 {
    /* 0x0 */ u16 x;
    /* 0x2 */ u16 y;
    /* 0x4 */ u16 width;
    /* 0x6 */ u16 height;
};
CHECK_SIZEOF(UnkStaffRollGlyph_80341CD4, 0x8);

/* The header; glyphs covers the characters from ' ' on. */
struct UnkStaffRollData_80341CD4 {
    /* 0x00 */ char magic[4]; /* "SSRD" */
    /* 0x04 */ s32 spacing;   /* the advance after each character, in pixels */
    /* 0x08 */ s32 field_0x8;
    /* 0x0C */ float scale;
    /* 0x10 */ u32 pageCount;
    /* 0x14 */ UnkStaffRollPage_80341CD4 *pages;
    /* 0x18 */ u32 glyphCount;
    /* 0x1C */ UnkStaffRollGlyph_80341CD4 *glyphs;
};
CHECK_SIZEOF(UnkStaffRollData_80341CD4, 0x20);

/* The timing state that the staff roll task shares with its movie list and its text
 * (placeholder name; member names inferred). Each page shows for pageTime seconds; alpha fades
 * the text in over fadeInTime and out over fadeInTime before the end of the page. */
struct UnkStaffRollState_80342244 {
    /* 0x00 */ UnkStaffRollData_80341CD4 *data;
    /* 0x04 */ s32 route;
    /* 0x08 */ float totalTime;
    /* 0x0C */ float pageTime;
    /* 0x10 */ float fadeInTime;
    /* 0x14 */ float fadeOutTime;
    /* 0x18 */ float elapsed;
    /* 0x1C */ float pageElapsed;
    /* 0x20 */ u32 field_0x20; /* not accessed */
    /* 0x24 */ float alpha;
    /* 0x28 */ s32 page;
    /* 0x2C */ s32 layout;
};
CHECK_SIZEOF(UnkStaffRollState_80342244, 0x30);

namespace AdvReal {
namespace StaffRoll {

class StaffRollDrawTask;

/* AdvReal::StaffRoll::StaffRollTask (class name from RTTI, base Task, vtable at USA
 * 0x8055EDA8): loads "stafroll/StafRoll.srd", then shows its pages over a list of movies while
 * the route's song plays. There is one instance at a time (s_instance). */
class StaffRollTask : public Task {
  public:
    /* route (0 to 4) selects the song and the total time; when noSkip is 0, the START button
     * ends the roll. */
    StaffRollTask(Task *parent, s32 route, s32 noSkip);
    virtual ~StaffRollTask();
    virtual void Update(float dt);

    /* The live task, or null (name inferred; created by fn_80342398, cleared by the destructor). */
    static StaffRollTask *s_instance;

    /* Advances the page timer and the fade; returns 0 when the roll has ended. */
    int fn_80341E00(float dt);
    /* The load callback of m_request. */
    static void fn_80341CD4(UnkFileRequest_80045044 *request);

    /* 0x28 */ s32 m_route;
    /* 0x2C */ s32 m_state;
    /* 0x30 */ UnkStaffRollMovies_803437D8 *m_movies;
    /* 0x34 */ UnkStaffRollText_80343DA4 *m_text;
    /* 0x38 */ StaffRollDrawTask *m_drawTask;
    /* 0x3C */ UnkStaffRollState_80342244 m_roll;
    /* 0x6C */ s32 m_loaded;
    /* 0x70 */ s32 m_noSkip;
    /* 0x74 */ s32 m_skip;
    /* 0x78 */ UnkFileRequest_80045044 m_request;
};
CHECK_SIZEOF(StaffRollTask, 0x90);

/* AdvReal::StaffRoll::StaffRollDrawTask (class name from RTTI, base Task, vtable at USA
 * 0x8055EDC4): draws the movie and the text of the staff roll each frame. */
class StaffRollDrawTask : public Task {
  public:
    StaffRollDrawTask(Task *parent) : Task(parent), m_movies(0), m_text(0), m_roll(0) {}
    virtual ~StaffRollDrawTask();
    virtual void Update(float dt);

    /* 0x28 */ UnkStaffRollMovies_803437D8 *m_movies;
    /* 0x2C */ UnkStaffRollText_80343DA4 *m_text;
    /* 0x30 */ UnkStaffRollState_80342244 *m_roll;
};
CHECK_SIZEOF(StaffRollDrawTask, 0x38);

} // namespace StaffRoll
} // namespace AdvReal

#endif
