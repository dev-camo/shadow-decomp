#ifndef GAME_ADVERTISE_ADVREALSTAFFROLL_H
#define GAME_ADVERTISE_ADVREALSTAFFROLL_H

#include <dolphin/types.h>
#include "Game/System/Render.h"
#include "Game/System/Task.h"
#include "Game/System/FileManager.h"
#include "layout_check.h"

namespace AdvReal {
namespace StaffRoll {

class StaffRollMovies;
class StaffRollText;
class StaffRollDrawTask;

/* The file "stafroll/StafRoll.srd" (struct and member names inferred from the loader at USA
 * (GUPE8P) 0x80341CD4 and its readers). Offsets in the file are made absolute by the loader. */

/* One line of a page: KIND_HIGHLIGHT draws the line in the second colour, KIND_SEGA_LOGO draws the
 * SEGA logo instead of text; (x, y) is relative to the page's text origin. text is not const: the
 * original loads the character in every pass of ReadHexPair's loop (USA (GUPE8P) 0x80342500), and
 * through a pointer to const the compiler loads it in front of the loop. */
struct StaffRollLine {
    /* Values of kind (names inferred). */
    enum Kind { KIND_NORMAL = 0, KIND_HIGHLIGHT = 1, KIND_SEGA_LOGO = 2 };

    /* 0x0 */ s32 kind; /* a Kind value */
    /* 0x4 */ s16 x;
    /* 0x6 */ s16 y;
    /* 0x8 */ char *text;
};
CHECK_SIZEOF(StaffRollLine, 0xC);

/* One page of lines; layout (0 to 4) selects the screen positions of the movie and the text. */
struct StaffRollPage {
    /* 0x0 */ s32 layout;
    /* 0x4 */ u32 lineCount;
    /* 0x8 */ StaffRollLine *lines;
};
CHECK_SIZEOF(StaffRollPage, 0xC);

/* The rectangle of a character in the font texture, in texels. */
struct StaffRollGlyph {
    /* 0x0 */ u16 x;
    /* 0x2 */ u16 y;
    /* 0x4 */ u16 width;
    /* 0x6 */ u16 height;
};
CHECK_SIZEOF(StaffRollGlyph, 0x8);

/* The header; glyphs covers the characters from ' ' on. */
struct StaffRollData {
    /* 0x00 */ char magic[4]; /* "SSRD" */
    /* 0x04 */ s32 spacing;   /* the advance after each character, in pixels */
    /* 0x08 */ s32 field_0x8;
    /* 0x0C */ float scale;
    /* 0x10 */ u32 pageCount;
    /* 0x14 */ StaffRollPage *pages;
    /* 0x18 */ u32 glyphCount;
    /* 0x1C */ StaffRollGlyph *glyphs;
};
CHECK_SIZEOF(StaffRollData, 0x20);

/* The timing state that the staff roll task shares with its movie list and its text (struct and
 * member names inferred). Each page shows for pageTime seconds; alpha fades the text in over
 * fadeInTime and out over fadeInTime before the end of the page. */
struct StaffRollState {
    /* 0x00 */ StaffRollData *data;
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
CHECK_SIZEOF(StaffRollState, 0x30);

/* AdvReal::StaffRoll::StaffRollTask (class name from RTTI, base Task, vtable at USA (GUPE8P)
 * 0x8055EDA8): loads "stafroll/StafRoll.srd", then shows its pages over a list of movies while the
 * route's song plays. There is one instance at a time (s_instance). Method and enum names are
 * inferred. */
class StaffRollTask : public Task {
  public:
    /* Values of m_state (names inferred). */
    enum State { STATE_LOADING = 0, STATE_RUNNING = 1, STATE_FINISHED = 2 };

    /* route (0 to 4) selects the song and the total time; when noSkip is 0, the START button
     * ends the roll. */
    StaffRollTask(Task *parent, s32 route, s32 noSkip);
    virtual ~StaffRollTask();
    virtual void Update(float dt);

    /* Starts the staff roll, unless one is running. */
    static void Create(int route, int noSkip);
    /* Returns 1 when no staff roll is running. */
    static int IsFinished();
    /* Ends the running staff roll, if there is one, with its next update. m_noSkip does not
     * prevent that. */
    static void RequestSkip();

    /* The live task, or null (name inferred; created by Create, cleared by the destructor). */
    static StaffRollTask *s_instance;

    /* Advances the page timer and the fade; returns 0 when the roll has ended. */
    int Advance(float dt);
    /* The load callback of m_request. */
    static void OnLoadComplete(FileRequest *request);

    /* 0x28 */ s32 m_route;
    /* 0x2C */ int m_state; /* a State value */
    /* 0x30 */ StaffRollMovies *m_movies;
    /* 0x34 */ StaffRollText *m_text;
    /* 0x38 */ StaffRollDrawTask *m_drawTask;
    /* 0x3C */ StaffRollState m_roll;
    /* 0x6C */ s32 m_loaded;
    /* 0x70 */ s32 m_noSkip;
    /* 0x74 */ s32 m_skip;
    /* 0x78 */ FileRequest m_request;
};
CHECK_SIZEOF(StaffRollTask, 0x90);

/* AdvReal::StaffRoll::StaffRollDrawTask (class name from RTTI, base Task, vtable at USA (GUPE8P)
 * 0x8055EDC4): draws the movie and the text of the staff roll each frame. */
class StaffRollDrawTask : public Task {
  public:
    StaffRollDrawTask(Task *parent) : Task(parent), m_movies(0), m_text(0), m_roll(0) {}
    virtual ~StaffRollDrawTask();
    virtual void Update(float dt);

    /* 0x28 */ StaffRollMovies *m_movies;
    /* 0x2C */ StaffRollText *m_text;
    /* 0x30 */ StaffRollState *m_roll;
};
CHECK_SIZEOF(StaffRollDrawTask, 0x38);

} // namespace StaffRoll
} // namespace AdvReal

#endif
