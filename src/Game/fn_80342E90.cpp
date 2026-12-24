#include "Game/fn_80342E90.h"
#include "Game/TMovieManager.h"
#include "Game/UnkManager_801D3140.h"
#include "Game/UnkObject_800BB74C.h"
#include "rw/rwcore.h"

/* The event number of each movie; the files are "E<number>.sfd", and the last one is the opening
 * movie. */
static const s32 s_movieEvents[8] = {1001, 4101, 4201, 4102, 5024, 8003, 8201, 1001};

/* The movie files, in the order of s_movieEvents. */
static const char *s_movieFiles[8] = {
    "E1001.sfd", "E4101.sfd", "E4201.sfd", "E4102.sfd",
    "E5024.sfd", "E8003.sfd", "E8201.sfd", "OP.sfd",
};

/* The length of each movie in seconds, which sets its share of the pages. */
static const float s_movieLengths[8] = {105.6f, 63.9f, 24.19f, 63.9f, 36.0f, 20.19f, 42.24f, 76.9f};

/* The top left corner of the movie for each page layout. */
static s32 s_moviePositions[5][2] = {
    {0x20, 0x80}, {0x20, 0x80}, {0x150, 0x80}, {0x150, 0x80}, {0x20, 0x80},
};

/* Requires roll->data with at least one page. Starts the first movie without checking the result.
 * A failed first start is not retried: fn_80343568 starts a movie only once the roll passes the
 * current movie's last page, and then starts the next one. */
UnkStaffRollMovies_803437D8::UnkStaffRollMovies_803437D8(const UnkStaffRollState_80342244 *roll) {
    m_volume = -1.0f;
    m_head = NULL;
    m_current = NULL;
    m_alpha = 1.0f;
    if (roll->route != 4) {
        fn_80342E90(roll);
    } else {
        BuildRoute4List(roll);
    }
    fn_80036E78(s_movieFiles[m_current->movie], 0, NULL, NULL);
    m_volume = fn_80036464(0.0f);
}

UnkStaffRollMovies_803437D8::~UnkStaffRollMovies_803437D8() {
    TMovieManager *player;
    UnkStaffRollMovie_80342E90 *movie = m_head;
    player = lbl_805EE0B0;
    if (movie != NULL) {
        while (movie != NULL) {
            UnkStaffRollMovie_80342E90 *dead = movie;
            movie = movie->next;
            delete dead;
        }
        m_head = NULL;
    }
    if (player != NULL) {
        player->Finish();
    }
}

void UnkStaffRollMovies_803437D8::fn_80343730(const UnkStaffRollState_80342244 *roll) {
    fn_80343568(roll);
}

void UnkStaffRollMovies_803437D8::fn_8034369C(const UnkStaffRollState_80342244 *roll) {
    const s32 *position = s_moviePositions[roll->layout];
    if (lbl_805EE0B0 != NULL) {
        fn_80036570(position[0], position[1], 0.425f, 0.425f);
    }
    fn_80343228(position[0], position[1], 0.425f);
    if (m_alpha < 1.0f) {
        fn_8034306C(position[0], position[1], 0.425f);
    }
}

/* Starts the next movie once the roll passes the current movie's last page (first finishing the
 * one still playing; a failed start of the next movie is retried on the next update), wrapping to
 * the head. During a
 * movie's first page fade-in and its last page fade-out, m_alpha follows 1 - the text's alpha. */
void UnkStaffRollMovies_803437D8::fn_80343568(const UnkStaffRollState_80342244 *roll) {
    if (m_current != NULL) {
        if (roll->page > m_current->lastPage) {
            if (lbl_805EE0B0 != NULL) {
                lbl_805EE0B0->Finish();
            } else {
                UnkStaffRollMovie_80342E90 *next = m_current->next;
                if (next == NULL) {
                    next = m_head;
                }
                if (fn_80036E78(s_movieFiles[next->movie], 0, NULL, NULL)) {
                    m_current = next;
                    m_volume = -1.0f;
                }
            }
        }
        if (m_volume < 0.0f) {
            m_volume = fn_80036464(0.0f);
        }
        float time = roll->pageElapsed;
        float fadeIn = roll->fadeInTime;
        if (roll->page == m_current->firstPage && time < fadeIn) {
            m_alpha = 1.0f - roll->alpha;
        }
        if (roll->page == m_current->lastPage &&
            roll->pageTime - time - roll->fadeOutTime < fadeIn) {
            m_alpha = 1.0f - roll->alpha;
        }
    }
}

/* The outer and inner edges of the frame, for a 640x480 movie at a scale of 1; the frame fades
 * from black at the outer edge to clear at the inner edge. */
void UnkStaffRollMovies_803437D8::fn_80343228(int x, int y, float scale) {
    float xs[4] = {-1.0f, 641.0f, 8.0f, 632.0f};
    float ys[4] = {-1.0f, 481.0f, 8.0f, 472.0f};
    RwIm2DVertex vertices[4];
    vertices[0].z = 0.1f;
    vertices[0].emissiveColor.red = 0;
    vertices[0].emissiveColor.green = 0;
    vertices[0].emissiveColor.blue = 0;
    vertices[0].emissiveColor.alpha = 255;
    vertices[1].z = 0.1f;
    vertices[1].emissiveColor.red = 0;
    vertices[1].emissiveColor.green = 0;
    vertices[1].emissiveColor.blue = 0;
    vertices[1].emissiveColor.alpha = 0;
    vertices[2].z = 0.1f;
    vertices[2].emissiveColor.red = 0;
    vertices[2].emissiveColor.green = 0;
    vertices[2].emissiveColor.blue = 0;
    vertices[2].emissiveColor.alpha = 255;
    vertices[3].z = 0.1f;
    vertices[3].emissiveColor.red = 0;
    vertices[3].emissiveColor.green = 0;
    vertices[3].emissiveColor.blue = 0;
    vertices[3].emissiveColor.alpha = 0;
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);

    vertices[0].x = xs[0] * scale + x;
    vertices[0].y = ys[0] * scale + y;
    vertices[1].x = xs[2] * scale + x;
    vertices[1].y = ys[2] * scale + y;
    vertices[2].x = xs[0] * scale + x;
    vertices[2].y = ys[1] * scale + y;
    vertices[3].x = xs[2] * scale + x;
    vertices[3].y = ys[3] * scale + y;
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);

    vertices[0].x = xs[0] * scale + x;
    vertices[0].y = ys[0] * scale + y;
    vertices[1].x = xs[2] * scale + x;
    vertices[1].y = ys[2] * scale + y;
    vertices[2].x = xs[1] * scale + x;
    vertices[2].y = ys[0] * scale + y;
    vertices[3].x = xs[3] * scale + x;
    vertices[3].y = ys[2] * scale + y;
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);

    vertices[0].x = xs[1] * scale + x;
    vertices[0].y = ys[0] * scale + y;
    vertices[1].x = xs[3] * scale + x;
    vertices[1].y = ys[2] * scale + y;
    vertices[2].x = xs[1] * scale + x;
    vertices[2].y = ys[1] * scale + y;
    vertices[3].x = xs[3] * scale + x;
    vertices[3].y = ys[3] * scale + y;
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);

    vertices[0].x = xs[1] * scale + x;
    vertices[0].y = ys[1] * scale + y;
    vertices[1].x = xs[3] * scale + x;
    vertices[1].y = ys[3] * scale + y;
    vertices[2].x = xs[0] * scale + x;
    vertices[2].y = ys[1] * scale + y;
    vertices[3].x = xs[2] * scale + x;
    vertices[3].y = ys[3] * scale + y;
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
}

/* Darkens the movie by m_alpha (black with alpha 255 * m_alpha, converted through an unsigned
 * int, so m_alpha must be in [0, 1]).
 * //! @bug The width is 640 * scale + 8, but the bottom is top + 4.0f instead of a scaled height,
 * so only a 4-pixel strip along the top of the frame is darkened. */
void UnkStaffRollMovies_803437D8::fn_8034306C(int x, int y, float scale) {
    float left = x - 4.0f;
    float right = left + (640.0f * scale + 8.0f);
    float top = y - 4.0f;
    float bottom = 4.0f + top;
    RwIm2DVertex vertices[4];
    vertices[0].x = left;
    vertices[0].y = top;
    vertices[0].z = 0.1f;
    vertices[0].emissiveColor.red = 0;
    vertices[0].emissiveColor.green = 0;
    vertices[0].emissiveColor.blue = 0;
    vertices[0].emissiveColor.alpha = (RwUInt32)(255.0f * m_alpha);
    vertices[1].x = right;
    vertices[1].y = top;
    vertices[1].z = 0.1f;
    vertices[1].emissiveColor.red = 0;
    vertices[1].emissiveColor.green = 0;
    vertices[1].emissiveColor.blue = 0;
    vertices[1].emissiveColor.alpha = (RwUInt32)(255.0f * m_alpha);
    vertices[2].x = left;
    vertices[2].y = bottom;
    vertices[2].z = 0.1f;
    vertices[2].emissiveColor.red = 0;
    vertices[2].emissiveColor.green = 0;
    vertices[2].emissiveColor.blue = 0;
    vertices[2].emissiveColor.alpha = (RwUInt32)(255.0f * m_alpha);
    vertices[3].x = right;
    vertices[3].y = bottom;
    vertices[3].z = 0.1f;
    vertices[3].emissiveColor.red = 0;
    vertices[3].emissiveColor.green = 0;
    vertices[3].emissiveColor.blue = 0;
    vertices[3].emissiveColor.alpha = (RwUInt32)(255.0f * m_alpha);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
}

/* Rebuilds the list for the routes other than 4: movie 0, then movies 1 to 4 for the events the
 * save data records as watched, then the opening movie (7) for the remaining pages. Each movie gets
 * pages in proportion to its length (at least one each), and the opening movie ends on the last
 * page. Requires live save data (UnkObject_800BB74C) and a non-zero page count. */
void UnkStaffRollMovies_803437D8::fn_80342E90(const UnkStaffRollState_80342244 *roll) {
    UnkStaffRollMovie_80342E90 *movie = m_head;
    if (movie != NULL) {
        while (movie != NULL) {
            UnkStaffRollMovie_80342E90 *dead = movie;
            movie = movie->next;
            delete dead;
        }
        m_head = NULL;
    }
    movie = new UnkStaffRollMovie_80342E90;
    movie->movie = 0;
    movie->firstPage = 0;
    movie->lastPage = 1000;
    movie->next = NULL;
    float total = 0.0f;
    total += s_movieLengths[0];
    m_current = movie;
    m_head = movie;

    /* Movies 1 to 4 play only when the player has watched their event. */
    for (u32 i = 1; i < 5; i++) {
        int bit = fn_8025D280(s_movieEvents[i]);
        if (bit != -1 &&
            UnkObject_800BB74C::Instance()->field_0x0.field_0x30.field_0x1724.Test(bit)) {
            UnkStaffRollMovie_80342E90 *watched = new UnkStaffRollMovie_80342E90;
            watched->movie = i;
            watched->firstPage = 0;
            watched->lastPage = 0;
            watched->next = NULL;
            total += s_movieLengths[i];
            movie->next = watched;
            movie = watched;
        }
    }

    movie->next = new UnkStaffRollMovie_80342E90;
    movie = movie->next;
    movie->movie = 7;
    movie->lastPage = roll->data->pageCount;
    movie->next = NULL;
    total += s_movieLengths[7];

    /* Each movie but the last gets at least one page; the last one keeps the remaining pages,
     * and its lastPage stays pageCount, one past the final page index. */
    float pageTime = total / roll->data->pageCount;
    s32 page = 0;
    movie = m_head;
    do {
        s32 pages = 0.5f + s_movieLengths[movie->movie] / pageTime;
        page += pages > 0 ? pages : 1;
        movie->lastPage = page;
        movie = movie->next;
        movie->firstPage = page + 1;
    } while (movie->next != NULL);
}

/* Route 4 plays movie 6 first, then movies 0 to 7 in order (7 repeating) each time the page
 * layout changes. The function has no copy in the GameCube releases, whose constructor expands it;
 * the PS2 release (SLUS-21261) has it at 0x64E470. */
void UnkStaffRollMovies_803437D8::BuildRoute4List(const UnkStaffRollState_80342244 *roll) {
    const UnkStaffRollData_80341CD4 *data = roll->data;
    const UnkStaffRollPage_80341CD4 *page = data->pages;
    /* Matching workaround: movie is declared before next and assigned after it. When it is declared
     * with its value behind next, the two exchange r26 and r27 in the constructor (15 of 76 words
     * differ, the first at USA (GUPE8P) 0x803437F0); with next declared behind it, 62 words differ.
     * Revisit if a plain form gives these registers. */
    UnkStaffRollMovie_80342E90 *movie;
    u32 next = 0;

    movie = new UnkStaffRollMovie_80342E90;
    movie->movie = 6;
    movie->firstPage = 0;
    movie->lastPage = 1000;
    movie->next = NULL;
    m_current = movie;
    m_head = movie;
    s32 layout = page->layout;
    page++;
    for (u32 i = 1; i < data->pageCount; i++, page++) {
        if (page->layout != layout) {
            movie->lastPage = i - 1;
            movie->next = new UnkStaffRollMovie_80342E90;
            movie = movie->next;
            movie->movie = next;
            movie->firstPage = i;
            movie->lastPage = 1000;
            movie->next = NULL;
            layout = page->layout;
            if (next < 7) {
                next++;
            }
        }
    }
}
