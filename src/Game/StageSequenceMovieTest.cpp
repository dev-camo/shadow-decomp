/* StageSequence::MovieTest::Phase (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageSequenceMovieTest.h"
#include "Game/StageManager.h"
#include "Game/TMovieManager.h"
#include "Game/Task.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkLayer_8004DFB0.h"
#include "Game/UnkObject_80051734.h"
#include "Game/UnkString_8004F888.h"
#include "boost/bind.hpp"
#include "boost/shared_ptr.hpp"
#include "Game/StageMovie.h"
#include <cstdio>
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

extern "C" {
/* Debug font handle passed as the first argument to fn_80051400 (USA 0x805EE170; type/name
 * unknown). */
extern void *lbl_805EE170;
/* Draws debug text at character grid coordinates (col, row) with alignment flags using font
 * (USA 0x80051400; name/types inferred from body and callers). */
void fn_80051400(void *font, const char *text, int col, int row, int align);
}

namespace StageSequence {
namespace MovieTest {

class phaseImpl {
  public:
    phaseImpl();
    ~phaseImpl();
    void CollectMovieFiles();
    void Draw(RednerDrawArgs &args);
    bool Update();
    void Finish() {
        m_isFinished = true;
    }

    /* 0x000 */ boost::shared_ptr<StageBase::Base> m_stage;   /* name inferred */
    /* 0x008 */ boost::shared_ptr<UnkLayer_8004DFB0> m_layer; /* name inferred */
    /* 0x010 */ std::string m_movieNames[64];                 /* name inferred */
    /* 0x310 */ s32 m_movieCount;                             /* name inferred */
    /* 0x314 */ s32 m_selectedIndex;                          /* name inferred */
    /* 0x318 */ bool m_isFinished;                            /* name inferred */
    /* 0x31C */ s32 m_state;                                  /* name inferred; 0=menu, 1=playing */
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

static void DrawMovieStat(const char *label, s32 value, int row);

} // namespace

phaseImpl::phaseImpl() : m_isFinished(false), m_state(0) {
    CollectMovieFiles();
    m_layer = fn_8004E24C(fn_80046178()->m_levels[16]);
    m_layer->m_drawCallback =
        boost::function1<void, RednerDrawArgs &>(boost::bind(&phaseImpl::Draw, this, _1));
}

/* Matching workaround: auto_inline on around phaseImpl::~phaseImpl keeps
 * boost::checked_delete<phaseImpl> out of line in boost::scoped_ptr<phaseImpl>::~scoped_ptr
 * under -inline noauto (USA 0x8032FE0C; same pattern as StageSequencePlayHard.cpp). Revisit if a
 * cleaner inline trigger is found. */
#pragma auto_inline on
phaseImpl::~phaseImpl() {}
#pragma auto_inline reset

bool phaseImpl::Update() {
    if (m_isFinished) {
        m_stage.reset();
        return false;
    }

    switch (m_state) {
    case 0:
        if (IsPadUp(UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x8)) {
            m_selectedIndex--;
            if (m_selectedIndex < 0) {
                m_selectedIndex = 0;
            }
        } else if (IsPadDown(UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x8)) {
            m_selectedIndex++;
            if (m_selectedIndex >= m_movieCount) {
                m_selectedIndex = m_movieCount - 1;
            }
        } else if ((UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x8 & 0x400) ==
                   0x400) {
            m_stage = boost::shared_ptr<StageBase::Base>(
                new StageMovie(m_movieNames[m_selectedIndex].c_str()));
            m_state = 1;
        }
        return true;

    case 1:
        if (m_stage->UnkSlot1() != 1) {
            m_stage.reset();
            m_state = 0;
        }
        return true;
    }

    return false;
}

void phaseImpl::Draw(RednerDrawArgs & /* args */) {
    switch (m_state) {
    case 0:
        for (int i = 0; i < m_movieCount; i++) {
            char buf[64];
            if (i == m_selectedIndex) {
                std::sprintf(buf, "* %s", m_movieNames[i].c_str());
            } else {
                std::sprintf(buf, "  %s", m_movieNames[i].c_str());
            }
            fn_80051400(lbl_805EE170, buf, 1, i - 13, 1);
        }
        break;

    case 1:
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

namespace {

/* Matching workaround: non-inline static DrawMovieStat defined between Draw and CollectMovieFiles
 * under auto_inline on emits "%16s\t%d" into .sdata2 at +0x0C (after CollectMovieFiles's "." and
 * ".sfd" and before Draw case 0's "* %s" and "  %s") while still auto-inlining all 16 calls into
 * Draw case 1 (leaving DrawMovieStat dead-stripped by the linker). Without this, inline
 * DrawMovieStat places "%16s\t%d" at +0x1C after "  %s". Revisit if a cleaner source structure
 * reproduces the +0x0C .sdata2 literal order without auto_inline. */
#pragma auto_inline on
static void DrawMovieStat(const char *label, s32 value, int row) {
    char buf[64];
    std::sprintf(buf, "%16s\t%d", label, value);
    fn_80051400(lbl_805EE170, buf, 40, row, 1);
}
#pragma auto_inline reset

} // namespace

void phaseImpl::CollectMovieFiles() {
    UnkDirEntry_80044EAC *entries;
    int count = fn_80044EAC(fn_800371D8(), &entries, ".", 0);
    m_movieCount = 0;
    m_selectedIndex = 0;
    if (entries != 0) {
        for (int i = 0; i < count; i++) {
            if ((entries[i].flags & 2) != 0 && strstr(entries[i].name, ".sfd") != 0) {
                m_movieNames[m_movieCount] = entries[i].name;
                m_movieCount++;
            }
        }
        fn_80049B34(entries);
    }
}

Phase::Phase() : m_impl(new phaseImpl()) {}

Phase::~Phase() {}

bool Phase::UnkSlot1() {
    return m_impl->Update();
}

void Phase::UnkSlot2() {
    m_impl->Finish();
}

} // namespace MovieTest
} // namespace StageSequence
