/* StageMovie (file name inferred from the class name). Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/StageMovie.h"
#include "Game/NowLoading.h"
#include "Game/TMovieManager.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/Task.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/AllocateMemory.h"
#include "Game/FileManager.h"
#include "Game/GameState.h"
#include "Game/Render.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/EventMovieManager.h"
#include "Game/TMessageDisp.h"
#include "Game/UnkObject_80051734.h"
#include "Game/UnkObject_800BB74C.h"
#include "boost/bind.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <cstdio>
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

struct UnkEventScriptEntry_80173ED0 {
    /* 0x00 */ u8 field_0x00[0x4];
    /* 0x04 */ s32 frame;
    /* 0x08 */ s32 messageId;
    /* 0x0C */ u8 field_0x0C[0x80 - 0x0C];
};
CHECK_SIZEOF(UnkEventScriptEntry_80173ED0, 0x80);

/* Variable-length event script loaded from "event/event%04d.scr": a 0x188-byte header followed
 * by `count` contiguous 0x80-byte UnkEventScriptEntry_80173ED0 records. Callers must ensure the
 * loaded buffer holds at least `count` complete 0x80-byte entries starting at offset 0x188. */
struct UnkEventScript_80173ED0 {
    /* 0x000 */ u8 field_0x000[0x4];
    /* 0x004 */ s32 count;
    /* 0x008 */ u8 field_0x008[0x188 - 0x008];
    /* 0x188 */ UnkEventScriptEntry_80173ED0 entries[];
};
CHECK_SIZEOF(UnkEventScript_80173ED0, 0x188);

extern "C" {
void fn_80173ED0(UnkEventScript_80173ED0 *script);
}

static TMovieManager *GetMovieManager();

class StageMovie::SubtitlePlayer {
  public:
    explicit SubtitlePlayer(const char *path);
    ~SubtitlePlayer();
    void Update(s32 prevFrame, s32 curFrame);

    /* 0x00 */ boost::shared_ptr<TMessageDisp> m_msgData; /* name inferred */
    /* 0x08 */ UnkEventScript_80173ED0 *m_script;         /* name inferred */
};
CHECK_SIZEOF(StageMovie::SubtitlePlayer, 0xC);

StageMovie::SubtitlePlayer::SubtitlePlayer(const char *path) : m_script(0) {
    m_msgData = boost::shared_ptr<TMessageDisp>(new TMessageDisp("Movie", true));
    if (m_msgData.get() != 0) {
        UnkManager_80109D64::Instance()->Open(boost::weak_ptr<TMessageDisp>(m_msgData));
        int eventId;
        std::sscanf(path, "E%04d.sfd", &eventId);
        char scriptPath[64];
        std::sprintf(scriptPath, "event/event%04d.scr", eventId);
        m_script =
            static_cast<UnkEventScript_80173ED0 *>(FileManager::Instance()->Load(scriptPath, 0));
        if (m_script != 0) {
            fn_80173ED0(m_script);
        }
    }
}

StageMovie::SubtitlePlayer::~SubtitlePlayer() {
    if (m_script != 0) {
        FreeMemory(m_script);
        m_script = 0;
    }
    UnkManager_80109D64::Instance()->Close();
}

void StageMovie::SubtitlePlayer::Update(s32 prevFrame, s32 curFrame) {
    if (m_script == 0) {
        return;
    }
    s32 msgId;
    for (int i = 0; i < m_script->count; i++) {
        if (m_script->entries[i].frame > prevFrame && m_script->entries[i].frame <= curFrame) {
            msgId = m_script->entries[i].messageId;
            if (msgId >= 0) {
                UnkManager_80109D64::Instance()->EntryMessage(msgId, 0, 1, 0);
            }
        }
    }
}

StageMovie::StageMovie(const char *path)
    : StageBase::Base(StageBase::Kind::Movie), m_curFrame(0), m_prevFrame(0), m_unskippable(true),
      m_startDelay(2), m_retryCount(0), m_forceStop(false), m_state(0),
      m_subtitles(new SubtitlePlayer(path)) {
    NowLoading::Hide();
    strcpy(m_filename, path);
    UnkManager_80109D64 *msg = UnkManager_80109D64::Instance();
    msg->m_useCutsceneLayout = 1;
}

StageMovie::~StageMovie() {
    if (lbl_805EE0B0 != 0) {
        GetMovieManager()->Finish();
    }
    UnkManager_80109D64 *msg = UnkManager_80109D64::Instance();
    msg->m_useCutsceneLayout = 0;
}

/* Name inferred; original 8-byte helper at USA 0x802D2D38 called by ~StageMovie and Update. */
static TMovieManager *GetMovieManager() {
    return lbl_805EE0B0;
}

StageBase::EndMode::Id StageMovie::Update() {
    switch (m_state) {
    case 0:
        if (m_startDelay == 0) {
            if (StartMovie()) {
                if (m_eventId != 0x3E9) {
                    fn_80173834(0.0f, 1);
                    m_state = 1;
                } else {
                    m_state = 4;
                    m_fadeDelay = 0.5f;
                }
            } else {
                m_retryCount++;
                if (m_retryCount > 100) {
                    m_state = 2;
                }
            }
        } else {
            m_startDelay--;
        }
        return StageBase::EndMode::Running;

    case 1:
        if (lbl_805EE0B0 != 0) {
            if ((!m_unskippable &&
                 (UnkObjectSingleton_80051734::Instance()->m_states[4].pressed & 0x400) == 0x400) ||
                m_forceStop) {
                GetMovieManager()->Finish();
            }
            return StageBase::EndMode::Running;
        }
        m_state = 3;
        break;

    case 4:
        m_fadeDelay -= g_gameState.frameTime.character.time;
        if (m_fadeDelay <= 0.0f) {
            fn_80173834(0.0f, 1);
            m_state = 1;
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
