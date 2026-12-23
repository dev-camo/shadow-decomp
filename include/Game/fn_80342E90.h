#ifndef GAME_FN_80342E90_H
#define GAME_FN_80342E90_H

#include <dolphin/types.h>
#include "Game/AdvRealStaffRoll.h"
#include "layout_check.h"

/* A movie of the staff roll and the pages it plays under (placeholder name; member names
 * inferred). movie indexes the movie file table (0 to 7). firstPage and lastPage are inclusive
 * page indices; the last movie's lastPage is 1000 or pageCount, past the final page, so it
 * plays until the roll ends. */
struct UnkStaffRollMovie_80342E90 {
    /* 0x0 */ s32 movie;
    /* 0x4 */ s32 firstPage;
    /* 0x8 */ s32 lastPage;
    /* 0xC */ UnkStaffRollMovie_80342E90 *next;
};
CHECK_SIZEOF(UnkStaffRollMovie_80342E90, 0x10);

/* The list of movies that play behind the staff roll text, one after another (placeholder name;
 * member names inferred). */
class UnkStaffRollMovies_803437D8 {
  public:
    /* Builds the list and starts its first movie silenced. */
    UnkStaffRollMovies_803437D8(const UnkStaffRollState_80342244 *roll);
    /* Frees the list and finishes the playing movie, if any. */
    ~UnkStaffRollMovies_803437D8();

    void fn_80343730(const UnkStaffRollState_80342244 *roll);
    /* Draws the movie, its frame and the fade. */
    void fn_8034369C(const UnkStaffRollState_80342244 *roll);

    /* Builds the list for routes 0 to 3: the movies the player has unlocked, sharing the pages in
     * proportion to their lengths, and the final movie. */
    void fn_80342E90(const UnkStaffRollState_80342244 *roll);
    /* Builds the list for route 4 (name inferred). */
    void BuildRoute4List(const UnkStaffRollState_80342244 *roll);
    /* Switches to the next movie when the page passes the current one's last page, keeps the
     * movie silenced and fades it at the ends. */
    void fn_80343568(const UnkStaffRollState_80342244 *roll);
    /* Draws a frame around a 640x480 rectangle scaled by scale at (x, y). */
    void fn_80343228(int x, int y, float scale);
    /* Draws a black quad over the movie with the fade's alpha. */
    void fn_8034306C(int x, int y, float scale);

    /* 0x0 */ float m_volume; /* the movie's volume before it was silenced, or -1 */
    /* 0x4 */ UnkStaffRollMovie_80342E90 *m_head;
    /* 0x8 */ UnkStaffRollMovie_80342E90 *m_current;
    /* 0xC */ float m_alpha; /* 1 when the movie shows fully */
};
CHECK_SIZEOF(UnkStaffRollMovies_803437D8, 0x10);

#endif
