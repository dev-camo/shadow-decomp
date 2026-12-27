/* StageSequence::MovieTest::Phase (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageSequenceMovieTest.h"
#include "Game/StageManager.h"
#include "Game/TMovieManager.h"
#include "Game/Task.h"
#include "Game/AllocateMemory.h"
#include "Game/FileManager.h"
#include "Game/Render.h"
#include "Game/UnkObject_80051734.h"
#include "Game/UnkString_8004F888.h"
#include "boost/bind.hpp"
#include "boost/shared_ptr.hpp"
#include "Game/StageMovie.h"
#include "Game/RsFramework.h"
#include "Game/main.h"
#include <cstdio>
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

namespace StageSequence {
namespace MovieTest {

class phaseImpl {
  public:
    /* m_state values (names inferred from Update and Draw). */
    enum State { STATE_MENU = 0, STATE_PLAYING = 1 };

    phaseImpl();
    ~phaseImpl();
    void CollectMovieFiles();
    void Draw(RednerDrawArgs &args);
    void DrawMovieStat(const char *label, s32 value, int row); /* name inferred */
    bool Update();
    void RequestExit() {
        m_isFinished = true;
    }

    /* 0x000 */ boost::shared_ptr<StageBase::Base> m_stage; /* name inferred */
    /* 0x008 */ boost::shared_ptr<Render> m_layer;          /* name inferred */
    /* 0x010 */ std::string m_movieNames[64];               /* name inferred */
    /* 0x310 */ s32 m_movieCount;                           /* name inferred */
    /* 0x314 */ s32 m_selectedIndex;                        /* name inferred */
    /* 0x318 */ bool m_isFinished;                          /* name inferred */
    /* 0x31C */ State m_state;                              /* name inferred */
};
CHECK_SIZEOF(phaseImpl, 0x320);

namespace {

/* Matching workaround: duplicated mask checks in IsPadUp and IsPadDown reproduce the original
 * two-branch bne / bool-materialization sequence in phaseImpl::Update (USA 0x80330378..0x803303A4
 * and 0x803303D0..0x803303FC; likely two input flag constants that map to the same bit on GC).
 * Simplifying to a single test removes both second branches and shrinks Update from 0x1C4 bytes.
 * Passing bits as a parameter keeps both helpers inlineable now that
 * UnkObjectSingleton_80051734::Instance() is an inline template function (at this unit's inline
 * level, a helper whose body calls Instance() is no longer expanded).
 * Revisit if the original pad input flag constants or helper are recovered. */
inline bool IsPadUp(u32 bits) {
    if ((bits & 0x40) == 0x40) {
        return true;
    }
    if ((bits & 0x40) == 0x40) {
        return true;
    }
    return false;
}

inline bool IsPadDown(u32 bits) {
    if ((bits & 0x80) == 0x80) {
        return true;
    }
    if ((bits & 0x80) == 0x80) {
        return true;
    }
    return false;
}

} // namespace

phaseImpl::phaseImpl() : m_isFinished(false), m_state(STATE_MENU) {
    CollectMovieFiles();
    m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Gindows));
    m_layer->m_drawCallback =
        boost::function1<void, RednerDrawArgs &>(boost::bind(&phaseImpl::Draw, this, _1));
}

phaseImpl::~phaseImpl() {}

bool phaseImpl::Update() {
    if (m_isFinished) {
        m_stage.reset();
        return false;
    }

    switch (m_state) {
    case STATE_MENU:
        if (IsPadUp(UnkObjectSingleton_80051734::Instance()->m_states[0].pressed)) {
            m_selectedIndex--;
            if (m_selectedIndex < 0) {
                m_selectedIndex = 0;
            }
        } else if (IsPadDown(UnkObjectSingleton_80051734::Instance()->m_states[0].pressed)) {
            m_selectedIndex++;
            if (m_selectedIndex >= m_movieCount) {
                m_selectedIndex = m_movieCount - 1;
            }
        } else if ((UnkObjectSingleton_80051734::Instance()->m_states[0].pressed & 0x400) ==
                   0x400) {
            m_stage = boost::shared_ptr<StageBase::Base>(
                new StageMovie(m_movieNames[m_selectedIndex].c_str()));
            m_state = STATE_PLAYING;
        }
        return true;

    case STATE_PLAYING:
        if (m_stage->Update() != StageBase::EndMode::Running) {
            m_stage.reset();
            m_state = STATE_MENU;
        }
        return true;
    }

    return false;
}

void phaseImpl::Draw(RednerDrawArgs & /* args */) {
    switch (m_state) {
    case STATE_MENU:
        for (int i = 0; i < m_movieCount; i++) {
            char buf[64];
            if (i == m_selectedIndex) {
                std::sprintf(buf, "* %s", m_movieNames[i].c_str());
            } else {
                std::sprintf(buf, "  %s", m_movieNames[i].c_str());
            }
            RsCharsetPrint(charSet_Debug, buf, 1, i - 13, 1);
        }
        break;

    case STATE_PLAYING:
        if (lbl_805EE0B0 != 0) {
            TMovieManager *mgr = lbl_805EE0B0;
            DrawMovieStat("frmid", mgr->m_frame.frmid, -13);
            DrawMovieStat("width", mgr->m_frame.width, -12);
            DrawMovieStat("height", mgr->m_frame.height, -11);
            DrawMovieStat("x_mb", mgr->m_frame.x_mb, -10);
            DrawMovieStat("y_mb", mgr->m_frame.y_mb, -9);
            DrawMovieStat("fps", mgr->m_frame.fps, -8);
            DrawMovieStat("fno", mgr->m_frame.fno, -7);
            DrawMovieStat("time", mgr->m_frame.time, -6);
            DrawMovieStat("tunit", mgr->m_frame.tunit, -5);
            DrawMovieStat("concat_cnt", mgr->m_frame.concat_cnt, -4);
            DrawMovieStat("fno_per_file", mgr->m_frame.fno_per_file, -3);
            DrawMovieStat("time_per_file", mgr->m_frame.time_per_file, -2);
            DrawMovieStat("errcnt", mgr->m_frame.errcnt, -1);
            DrawMovieStat("rcvcnt", mgr->m_frame.rcvcnt, 0);
            DrawMovieStat("usrdatsize", mgr->m_frame.usrdatsize, 1);
            DrawMovieStat("sud_size", mgr->m_frame.sud_size, 2);
        }
        break;
    }
}

/* Draws one line of statistics. The compiler expands all 16 calls in Draw; the North American Xbox
 * release has it as a function of its own (0x23A7F0), which gets the object. Its place here is
 * inferred from .sdata2: "%16s\t%d" (+0x0C) stands between the strings of CollectMovieFiles ("."
 * and ".sfd") and those of Draw ("* %s", "  %s"). */
void phaseImpl::DrawMovieStat(const char *label, s32 value, int row) {
    char buf[64];
    std::sprintf(buf, "%16s\t%d", label, value);
    RsCharsetPrint(charSet_Debug, buf, 40, row, 1);
}

void phaseImpl::CollectMovieFiles() {
    DirectoryEntry *entries;
    int count = FileManager::Instance()->ReadDirectory(&entries, ".", 0);
    m_movieCount = 0;
    m_selectedIndex = 0;
    if (entries != 0) {
        for (int i = 0; i < count; i++) {
            if ((entries[i].flags & 2) != 0 && strstr(entries[i].name, ".sfd") != 0) {
                m_movieNames[m_movieCount] = entries[i].name;
                m_movieCount++;
            }
        }
        FreeMemory(entries);
    }
}

Phase::Phase() : m_impl(new phaseImpl()) {}

Phase::~Phase() {}

bool Phase::Update() {
    return m_impl->Update();
}

void Phase::RequestExit() {
    m_impl->RequestExit();
}

} // namespace MovieTest
} // namespace StageSequence
