#include "Game/AdvRealStaffRoll.h"
#include "Game/Render.h"
#include "Game/Singleton.h"
#include "Game/StageManager.h"
#include "Game/TPauseManager.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkObject_80051734.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_80204874.h"
#include "Game/fn_80342E90.h"
#include "Game/fn_80343908.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "rw/rwcore.h"
#include <cstdint>
#include <cstring>

using namespace Sonicteam::System;

namespace AdvReal {
namespace StaffRoll {

/* The song of each route. */
static const char *s_songs[5] = {
    "sng_vox02.adx", "sng_vox05.adx", "sng_vox04.adx", "sng_vox03.adx", "sng_EV_music3.adx",
};

/* The length of each route's staff roll in seconds. */
static const float s_totalTimes[5] = {205.0f, 203.75f, 208.5f, 200.5f, 280.0f};

void StaffRollDrawTask::Update(float dt) {
    if (m_movies != NULL) {
        m_movies->fn_8034369C(m_roll);
    }
    if (m_text != NULL) {
        m_text->fn_803439D0(m_roll);
    }
}

StaffRollDrawTask::~StaffRollDrawTask() {}

} // namespace StaffRoll
} // namespace AdvReal

using AdvReal::StaffRoll::StaffRollTask;

StaffRollTask *StaffRollTask::s_instance;

extern "C" {

void fn_80342398(int route, int noSkip) {
    if (StaffRollTask::s_instance == NULL) {
        StaffRollTask::s_instance =
            new StaffRollTask(UnkTaskManager_8001C4F8::Instance()->GetLayer(3), route, noSkip);
    }
}

int fn_80342388(void) {
    return StaffRollTask::s_instance == NULL;
}

void fn_80342370(void) {
    if (StaffRollTask::s_instance != NULL) {
        StaffRollTask::s_instance->m_skip = 1;
    }
}

} // extern "C"

namespace AdvReal {
namespace StaffRoll {

/* The fade colour (black). */
static const RwRGBA s_fadeColor = {0, 0, 0, 0};

StaffRollTask::StaffRollTask(Task *parent, s32 route, s32 noSkip)
    : Task(parent), m_route(route), m_state(0), m_movies(NULL), m_text(NULL), m_drawTask(NULL),
      m_loaded(0), m_noSkip(noSkip), m_skip(0) {
    memset(&m_roll, 0, sizeof(m_roll));
    m_roll.route = route;
    m_roll.totalTime = s_totalTimes[route];
    m_roll.fadeInTime = 0.75f;
    m_roll.fadeOutTime = 0.1f;
    m_roll.alpha = 1.0f;

    m_request.path = "stafroll/StafRoll.srd";
    m_request.data = NULL;
    m_request.field_0x8 = 0;
    m_request.userData = this;
    m_request.callback = fn_80341CD4;
    //! @bug The file queue copies the unset sixth word of the request (USA (GUPE8P) 0x800455A0).
    /* Matching workaround: setting that word adds a store to this constructor. Initialise it only
     * in portable builds. Revisit if an earlier writer is found. */
#ifndef SHADOW_MATCHING
    m_request.field_0x14 = 0;
#endif
    if (!UnkFileManager_800371D8::Instance()->LoadAsync(&m_request, 1)) {
        Finish();
    }

    fn_802051F8(0.75f);
    fn_80204874(&s_fadeColor);
    Singleton<UnkManager_80044254, CreateStatic<UnkManager_80044254> >::Instance()->SetAlpha(1.0f);
    TPauseManager *pause = fn_800BADE8();
    fn_801E2F28(pause);
    fn_801E2EDC(pause);
    pause->field_0x30 = 0;
}

StaffRollTask::~StaffRollTask() {
    if (m_drawTask != NULL) {
        m_drawTask->Finish();
        m_drawTask = NULL;
    }
    if (m_text != NULL) {
        delete m_text;
        m_text = NULL;
    }
    if (m_movies != NULL) {
        delete m_movies;
        m_movies = NULL;
    }
    if (m_request.data != NULL) {
        fn_80049B34(m_request.data);
        m_request.data = NULL;
    }
    s_instance = NULL;
    TPauseManager *pause = fn_800BADE8();
    pause->field_0x30 = 1;
}

void StaffRollTask::Update(float dt) {
    switch (m_state) {
    case 0:
        if (m_loaded != 0) {
            if (m_text == NULL) {
                m_text = new UnkStaffRollText_80343DA4(&m_roll);
            }
            if (m_text->fn_80343CA0(&m_roll) != 0) {
                /* Requires at least one page (unchecked division and page reads). */
                m_roll.pageTime = m_roll.totalTime / m_roll.data->pageCount;
                m_movies = new UnkStaffRollMovies_803437D8(&m_roll);
                m_drawTask =
                    new StaffRollDrawTask(UnkLayerManager_80046178::Instance()->GetLevel(14));
                m_drawTask->m_roll = &m_roll;
                m_drawTask->m_movies = m_movies;
                m_drawTask->m_text = m_text;
                m_state = 1;
                fn_80173834(0.0f, 1);
                fn_801D524C(Singleton<UnkSoundManager_80053164,
                                      CreateStatic<UnkSoundManager_80053164> >::Instance(),
                            s_songs[m_route]);
            }
        }
        break;
    case 1:
        if (fn_80341E00(dt) != 0) {
            m_movies->fn_80343730(&m_roll);
            m_text->fn_80343C9C(&m_roll);
        } else {
            m_state = 2;
            m_drawTask->Finish();
            m_drawTask = NULL;
            Finish();
            fn_801D522C(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance());
        }
        break;
    case 2:
        break;
    }
}

/* Advances the page timer and the text fade; returns 0 when the player skips (unless m_noSkip),
 * fn_80342370 requests a skip or the last page ends.
 * @bug Route 4 reads the next page's layout before the page count check, so after the last page
 * it reads the entry past the page array (unchecked) and stores its layout before returning 0.
 * Portable builds return before that read; the matching build keeps the original order. */
int StaffRollTask::fn_80341E00(float dt) {
    if ((m_noSkip == 0 &&
         (Singleton<UnkObject_80051734, CreateStatic<UnkObject_80051734> >::Instance()
              ->GetElement(4)
              .field_0x8 &
          0x400) == 0x400) ||
        m_skip != 0) {
        return 0;
    }

    m_roll.elapsed += dt;
    m_roll.pageElapsed += dt;
    if (m_roll.pageElapsed >= m_roll.pageTime) {
        m_roll.pageElapsed = 0.0f;
        m_roll.page++;
        if (m_roll.route != 4) {
            m_roll.layout = 4;
        } else {
#ifndef SHADOW_MATCHING
            /* Portable builds end the roll here instead of reading past the page array. */
            if (m_roll.page >= m_roll.data->pageCount) {
                return 0;
            }
#endif
            m_roll.layout = m_roll.data->pages[m_roll.page].layout;
        }
        if (m_roll.page >= m_roll.data->pageCount) {
            return 0;
        }
    }

    float time = m_roll.pageElapsed;
    float fadeIn = m_roll.fadeInTime;
    float fadeOut = m_roll.fadeOutTime;
    if (time < fadeIn) {
        m_roll.alpha = time / fadeIn;
    } else {
        float left = m_roll.pageTime - time;
        m_roll.alpha = 1.0f;
        left -= fadeOut;
        if (m_roll.page < m_roll.data->pageCount - 1) {
            if (left < fadeIn) {
                m_roll.alpha = left / fadeIn;
                if (m_roll.alpha < 0.0f) {
                    m_roll.alpha = 0.0f;
                }
            }
        } else if (left < 1.0f + fadeIn) {
            fn_80173878(1.0f, 0, 1);
        }
    }
    return 1;
}

/* The load callback: byte-swaps the "SSRD" file in place and turns its offsets into pointers.
 * The result of the magic comparison is ignored, and the counts and offsets are not checked: the
 * file must be a valid staff roll file. Requires the load to have succeeded (request->data
 * non-null). The pointers are converted in place, so the file's offset fields must be as wide as a
 * pointer (32-bit slots), and the swaps assume a big-endian target reading a little-endian file. */
void StaffRollTask::fn_80341CD4(UnkFileRequest_80045044 *request) {
    UnkStaffRollData_80341CD4 *data = (UnkStaffRollData_80341CD4 *)request->data;
    strncmp(data->magic, "SSRD", 4);
    RwMemNative32(&data->spacing, sizeof(*data) - sizeof(data->magic));
    data->pages = (UnkStaffRollPage_80341CD4 *)((std::uintptr_t)data + (std::uintptr_t)data->pages);
    data->glyphs =
        (UnkStaffRollGlyph_80341CD4 *)((std::uintptr_t)data + (std::uintptr_t)data->glyphs);

    UnkStaffRollPage_80341CD4 *page = data->pages;
    for (u32 i = 0; i < data->pageCount; i++, page++) {
        RwMemNative32(page, sizeof(*page));
        page->lines =
            (UnkStaffRollLine_80341CD4 *)((std::uintptr_t)data + (std::uintptr_t)page->lines);
        UnkStaffRollLine_80341CD4 *line = page->lines;
        for (u32 j = 0; j < page->lineCount; j++, line++) {
            RwMemNative32(&line->kind, sizeof(line->kind));
            RwMemNative16(&line->x, sizeof(line->x) + sizeof(line->y));
            RwMemNative32(&line->text, sizeof(line->text));
            line->text = (const char *)((std::uintptr_t)data + (std::uintptr_t)line->text);
        }
    }

    UnkStaffRollGlyph_80341CD4 *glyph = data->glyphs;
    for (u32 i = 0; i < data->glyphCount; i++, glyph++) {
        RwMemNative16(glyph, sizeof(*glyph));
    }

    StaffRollTask *task = (StaffRollTask *)request->userData;
    task->m_request.data = request->data;
    task->m_roll.data = data;
    task->m_loaded = 1;
}

} // namespace StaffRoll
} // namespace AdvReal
