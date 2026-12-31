#ifndef GAME_ADVERTISE_STAFFROLLMOVIES_H
#define GAME_ADVERTISE_STAFFROLLMOVIES_H

#include <dolphin/types.h>
#include "Game/Advertise/AdvRealStaffRoll.h"
#include "layout_check.h"

namespace AdvReal {
namespace StaffRoll {

/* A movie of the staff roll and the pages it plays under (struct and member names inferred).
 * movie indexes the movie file table (0 to 7). firstPage and lastPage are inclusive page indices;
 * the last movie's lastPage is 1000 or pageCount, past the final page, so it plays until the roll
 * ends. */
struct StaffRollMovie {
    /* 0x0 */ s32 movie;
    /* 0x4 */ s32 firstPage;
    /* 0x8 */ s32 lastPage;
    /* 0xC */ StaffRollMovie *next;
};
CHECK_SIZEOF(StaffRollMovie, 0x10);

/* The list of movies that play behind the staff roll text, one after another (class, file and
 * member names inferred). */
class StaffRollMovies {
  public:
    /* Builds the list and starts its first movie silenced. */
    StaffRollMovies(const StaffRollState *roll);
    /* Frees the list and finishes the playing movie, if any. */
    ~StaffRollMovies();

    void Update(const StaffRollState *roll);
    /* Draws the movie, its border and the fade. */
    void Draw(const StaffRollState *roll);

    /* Builds the list for routes 0 to 3: the movies the player has unlocked, sharing the pages in
     * proportion to their lengths, and the final movie. */
    void BuildRouteList(const StaffRollState *roll);
    /* Builds the list for route 4 (name inferred). */
    void BuildRoute4List(const StaffRollState *roll);
    /* Switches to the next movie when the page passes the current one's last page, keeps the
     * movie silenced and fades it at the ends. */
    void UpdatePlayback(const StaffRollState *roll);
    /* Draws a border around a 640x480 rectangle scaled by scale at (x, y). */
    void DrawBorder(int x, int y, float scale);
    /* Draws a black quad over the movie with the fade's alpha. */
    void DrawFade(int x, int y, float scale);

    /* 0x0 */ float m_volume; /* the movie's volume before it was silenced, or -1 */
    /* 0x4 */ StaffRollMovie *m_head;
    /* 0x8 */ StaffRollMovie *m_current;
    /* 0xC */ float m_alpha; /* 1 when the movie shows fully */
};
CHECK_SIZEOF(StaffRollMovies, 0x10);

} // namespace StaffRoll
} // namespace AdvReal

#endif
