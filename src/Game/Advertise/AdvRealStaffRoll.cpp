#include "Game/Advertise/AdvRealStaffRoll.h"
#include "Game/System/AllocateMemory.h"
#include "Game/System/Render.h"
#include "Game/System/Singleton.h"
#include "Game/Stage/StageManager.h"
#include "Game/Common/TPauseManager.h"
#include "Game/System/Fade.h"
#include "Game/Peripheral/GamePeripheral.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Advertise/StaffRollMovies.h"
#include "Game/Advertise/StaffRollText.h"
#include "Game/Common/TaskManager.h"
#include "rw/rwcore.h"
#include <cstdint>
#include <cstring>

using namespace Sonicteam::System;
using Sonicteam::System::Peripheral::PadState;

namespace AdvReal {
namespace StaffRoll {

/* The song of each route. */
static const char *s_songs[5] = {
    "sng_vox02.adx", "sng_vox05.adx", "sng_vox04.adx", "sng_vox03.adx", "sng_EV_music3.adx",
};

/* The length of each route's staff roll in seconds. */
static const float s_totalTimes[5] = {205.0f, 203.75f, 208.5f, 200.5f, 280.0f};

void StaffRollDrawTask::Update(float dt) {
    if (m_movies) {
        m_movies->Draw(m_roll);
    }
    if (m_text) {
        m_text->Draw(m_roll);
    }
}

StaffRollDrawTask::~StaffRollDrawTask() {}

StaffRollTask *StaffRollTask::s_instance;

void StaffRollTask::Create(int route, int noSkip) {
    if (!s_instance) {
        s_instance =
            new StaffRollTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Scene), route, noSkip);
    }
}

int StaffRollTask::IsFinished() {
    return s_instance == NULL;
}

void StaffRollTask::RequestSkip() {
    if (s_instance) {
        s_instance->m_skip = 1;
    }
}

/* The fade colour (black). */
static const RwRGBA s_fadeColor = {0, 0, 0, 0};

StaffRollTask::StaffRollTask(Task *parent, s32 route, s32 noSkip)
    : Task(parent), m_route(route), m_state(STATE_LOADING), m_movies(NULL), m_text(NULL),
      m_drawTask(NULL), m_loaded(0), m_noSkip(noSkip), m_skip(0) {
    memset(&m_roll, 0, sizeof(m_roll));
    m_roll.route = route;
    m_roll.totalTime = s_totalTimes[route];
    m_roll.fadeInTime = 0.75f;
    m_roll.fadeOutTime = 0.1f;
    m_roll.alpha = 1.0f;

    m_request.path = "stafroll/StafRoll.srd";
    m_request.data = NULL;
    m_request.size = 0;
    m_request.userData = this;
    m_request.callback = OnLoadComplete;
    //! @bug The file queue copies the unset sixth word of the request (USA (GUPE8P) 0x800455A0).
    /* Matching workaround: setting that word adds a store to this constructor. Initialise it only
     * in portable builds. Revisit if an earlier writer is found. */
#ifndef SHADOW_MATCHING
    m_request.field_0x14 = 0;
#endif
    if (!FileManager::Instance()->LoadAsync(&m_request, READ_PRIORITY_NORMAL)) {
        Finish();
    }

    SetFadeDuration(0.75f);
    SetFadeColor(&s_fadeColor);
    FadeManagerSingleton::Instance()->SetAlpha(1.0f);
    TPauseManager::Instance()->Disable();
}

StaffRollTask::~StaffRollTask() {
    if (m_drawTask) {
        m_drawTask->Finish();
        m_drawTask = NULL;
    }
    if (m_text) {
        delete m_text;
        m_text = NULL;
    }
    if (m_movies) {
        delete m_movies;
        m_movies = NULL;
    }
    if (m_request.data) {
        FreeMemory(m_request.data);
        m_request.data = NULL;
    }
    s_instance = NULL;
    TPauseManager::Instance()->Enable();
}

void StaffRollTask::Update(float dt) {
    switch (m_state) {
    case STATE_LOADING:
        if (m_loaded != 0) {
            if (!m_text) {
                m_text = new StaffRollText(&m_roll);
            }
            if (m_text->PrepareFont(&m_roll) != 0) {
                /* Requires at least one page (unchecked division and page reads). */
                m_roll.pageTime = m_roll.totalTime / m_roll.data->pageCount;
                m_movies = new StaffRollMovies(&m_roll);
                m_drawTask = new StaffRollDrawTask(
                    RenderLevelManager::Instance()->GetLevel(RenderLevel_Sprite));
                m_drawTask->m_roll = &m_roll;
                m_drawTask->m_movies = m_movies;
                m_drawTask->m_text = m_text;
                m_state = STATE_RUNNING;
                FadeIn(TRUE, 0.0f);
                AudioManager::Instance()->PlayBGM(s_songs[m_route]);
            }
        }
        break;
    case STATE_RUNNING:
        if (Advance(dt) != 0) {
            m_movies->Update(&m_roll);
            m_text->Update(&m_roll);
        } else {
            m_state = STATE_FINISHED;
            m_drawTask->Finish();
            m_drawTask = NULL;
            Finish();
            AudioManager::Instance()->StopBGM();
        }
        break;
    case STATE_FINISHED:
        break;
    }
}

/* Advances the page timer and the text fade; returns 0 when the player skips (unless m_noSkip),
 * RequestSkip requests a skip or the last page ends.
 * @bug Route 4 reads the next page's layout before the page count check, so after the last page
 * it reads the entry past the page array (unchecked) and stores its layout before returning 0.
 * Portable builds return before that read; the matching build keeps the original order. */
int StaffRollTask::Advance(float dt) {
    if ((m_noSkip == 0 &&
         GamePeripheralSingleton::Instance()->IsPressed(4, PadState::BUTTON_START)) ||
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
            FadeOut(FALSE, TRUE, 1.0f);
        }
    }
    return 1;
}

/* The load callback: byte-swaps the "SSRD" file in place and turns its offsets into pointers.
 * The result of the magic comparison is ignored, and the counts and offsets are not checked: the
 * file must be a valid staff roll file. Requires the load to have succeeded (request->data
 * non-null). The pointers are converted in place, so the file's offset fields must be as wide as a
 * pointer (32-bit slots), and the swaps assume a big-endian target reading a little-endian file. */
void StaffRollTask::OnLoadComplete(FileRequest *request) {
    StaffRollData *data = static_cast<StaffRollData *>(request->data);
    strncmp(data->magic, "SSRD", 4);
    RwMemNative32(&data->spacing, sizeof(*data) - sizeof(data->magic));
    data->pages = reinterpret_cast<StaffRollPage *>(reinterpret_cast<std::uintptr_t>(data) +
                                                    reinterpret_cast<std::uintptr_t>(data->pages));
    data->glyphs = reinterpret_cast<StaffRollGlyph *>(
        reinterpret_cast<std::uintptr_t>(data) + reinterpret_cast<std::uintptr_t>(data->glyphs));

    StaffRollPage *page = data->pages;
    for (u32 i = 0; i < data->pageCount; i++, page++) {
        RwMemNative32(page, sizeof(*page));
        page->lines = reinterpret_cast<StaffRollLine *>(
            reinterpret_cast<std::uintptr_t>(data) + reinterpret_cast<std::uintptr_t>(page->lines));
        StaffRollLine *line = page->lines;
        for (u32 j = 0; j < page->lineCount; j++, line++) {
            RwMemNative32(&line->kind, sizeof(line->kind));
            RwMemNative16(&line->x, sizeof(line->x) + sizeof(line->y));
            RwMemNative32(&line->text, sizeof(line->text));
            line->text = reinterpret_cast<char *>(reinterpret_cast<std::uintptr_t>(data) +
                                                  reinterpret_cast<std::uintptr_t>(line->text));
        }
    }

    StaffRollGlyph *glyph = data->glyphs;
    for (u32 i = 0; i < data->glyphCount; i++, glyph++) {
        RwMemNative16(glyph, sizeof(*glyph));
    }

    StaffRollTask *task = static_cast<StaffRollTask *>(request->userData);
    task->m_request.data = request->data;
    task->m_roll.data = data;
    task->m_loaded = 1;
}

} // namespace StaffRoll
} // namespace AdvReal
