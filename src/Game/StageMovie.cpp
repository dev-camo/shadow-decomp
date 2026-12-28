/* StageMovie (file name inferred from the class name). Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/StageMovie.h"
#include "Game/NowLoading.h"
#include "Game/TMovieManager.h"
#include "Game/Task.h"
#include "Game/AllocateMemory.h"
#include "Game/FileManager.h"
#include "Game/GameState.h"
#include "Game/Render.h"
#include "Game/Fade.h"
#include "Game/MessageManager.h"
#include "Game/EventMovieManager.h"
#include "Game/PjsEventScript.h"
#include "Game/TMessageDisp.h"
#include "Game/GamePeripheral.h"
#include "Game/UnkObject_800BB74C.h"
#include "boost/bind.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <cstdio>
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

using Sonicteam::System::Peripheral::PadState;

static TMovieManager *GetMovieManager();

class StageMovie::SubtitlePlayer {
  public:
    explicit SubtitlePlayer(const char *path);
    ~SubtitlePlayer();
    void Update(s32 prevFrame, s32 curFrame);

    /* 0x00 */ boost::shared_ptr<TMessageDisp> m_msgData; /* name inferred */
    /* 0x08 */ PjsEventScriptData *m_script;              /* name inferred */
};
CHECK_SIZEOF(StageMovie::SubtitlePlayer, 0xC);

StageMovie::SubtitlePlayer::SubtitlePlayer(const char *path) : m_script(0) {
    m_msgData = boost::shared_ptr<TMessageDisp>(new TMessageDisp("Movie", true));
    if (m_msgData.get() != 0) {
        MessageManager::Instance()->Open(boost::weak_ptr<TMessageDisp>(m_msgData));
        int eventId;
        std::sscanf(path, "E%04d.sfd", &eventId);
        char scriptPath[64];
        std::sprintf(scriptPath, "event/event%04d.scr", eventId);
        m_script = static_cast<PjsEventScriptData *>(FileManager::Instance()->Load(scriptPath, 0));
        if (m_script != 0) {
            SwapEventScript(m_script);
        }
    }
}

StageMovie::SubtitlePlayer::~SubtitlePlayer() {
    if (m_script != 0) {
        FreeMemory(m_script);
        m_script = 0;
    }
    MessageManager::Instance()->Close();
}

void StageMovie::SubtitlePlayer::Update(s32 prevFrame, s32 curFrame) {
    if (m_script == 0) {
        return;
    }
    for (int i = 0; i < m_script->entryCount; i++) {
        if (m_script->entries[i].frame > prevFrame && m_script->entries[i].frame <= curFrame) {
            if (m_script->entries[i].messageId >= 0) {
                MessageManager::Instance()->EntryMessage(m_script->entries[i].messageId, 0, 1, 0);
            }
        }
    }
}

StageMovie::StageMovie(const char *path)
    : StageBase::Base(StageBase::Kind::Movie), m_curFrame(0), m_prevFrame(0), m_unskippable(true),
      m_startDelay(2), m_retryCount(0), m_forceStop(false), m_state(STATE_START),
      m_subtitles(new SubtitlePlayer(path)) {
    NowLoading::Hide();
    strcpy(m_filename, path);
    MessageManager *manager = MessageManager::Instance();
    manager->m_useCutsceneLayout = true;
}

StageMovie::~StageMovie() {
    if (lbl_805EE0B0 != 0) {
        GetMovieManager()->Finish();
    }
    MessageManager *manager = MessageManager::Instance();
    manager->m_useCutsceneLayout = false;
}

/* Name inferred; original 8-byte helper at USA 0x802D2D38 called by ~StageMovie and Update. */
static TMovieManager *GetMovieManager() {
    return lbl_805EE0B0;
}

StageBase::EndMode::Id StageMovie::Update() {
    switch (m_state) {
    case STATE_START:
        if (m_startDelay == 0) {
            if (StartMovie()) {
                if (m_eventId != 0x3E9) {
                    FadeIn(TRUE, 0.0f);
                    m_state = STATE_PLAYING;
                } else {
                    m_state = STATE_WAIT_FADE_IN;
                    m_fadeDelay = 0.5f;
                }
            } else {
                m_retryCount++;
                if (m_retryCount > 100) {
                    m_state = STATE_FAILED;
                }
            }
        } else {
            m_startDelay--;
        }
        return StageBase::EndMode::Running;

    case STATE_PLAYING:
        if (lbl_805EE0B0 != 0) {
            if ((!m_unskippable &&
                 GamePeripheralSingleton::Instance()->IsPressed(4, PadState::BUTTON_START)) ||
                m_forceStop) {
                GetMovieManager()->Finish();
            }
            return StageBase::EndMode::Running;
        }
        m_state = STATE_FINISHED;
        break;

    case STATE_FAILED:
    case STATE_FINISHED:
        break;

    case STATE_WAIT_FADE_IN:
        m_fadeDelay -= g_gameState.frameTime.character.time;
        if (m_fadeDelay <= 0.0f) {
            FadeIn(TRUE, 0.0f);
            m_state = STATE_PLAYING;
        }
        return StageBase::EndMode::Running;
    }

    return StageBase::EndMode::Movie;
}

void StageMovie::RequestExit() {
    m_forceStop = true;
}

void StageMovie::Draw(RednerDrawArgs & /* args */) {
    if (lbl_805EE0B0 != 0) {
        fn_80036570(0, 0, 1.0f, 1.0f);
        if (lbl_805EE0B0 != 0) {
            m_curFrame = lbl_805EE0B0->m_frame.frmid;
            m_subtitles->Update(m_prevFrame, m_curFrame);
            m_prevFrame = m_curFrame;
        }
    }
}

bool StageMovie::StartMovie() {
    std::sscanf(m_filename, "E%04d.sfd", &m_eventId);
    if (fn_80036E78(m_filename, 0, 0, 0)) {
        fn_801E4F70(UnkObject_800BB74C::Instance(), m_filename);
    } else {
        return false;
    }
    m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_SpriteBack));
    m_layer->m_drawCallback =
        boost::function1<void, RednerDrawArgs &>(boost::bind(&StageMovie::Draw, this, _1));
    int movieBit = EventMovieManager::GetMovieBit(m_eventId);
    if (movieBit != -1) {
        UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
        if (save->field_0x0.field_0x30.field_0x1724.Test(movieBit)) {
            m_unskippable = false;
        } else {
            m_unskippable = true;
        }
        save->field_0x0.field_0x30.field_0x1724.Set(movieBit);
    }
    NowLoading::Hide();
    return true;
}
