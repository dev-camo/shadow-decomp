/* SaveCycle::MessageDrawTask (class name from RTTI, task name "SaveMessageDrawTask") and
 * UnkManager_80117514 (placeholder file/class name; original filename unknown). Definitions are
 * in reverse address order (-inline deferred).
 *
 * NonMatching in all three regions (GUPE8P, GUPJ8P, GUPP8P):
 * - .rodata starts with the three axes from Game/FrameRotationAxes.h (0x24 bytes, USA 0x80506388),
 *   followed in the original by 0x1C zero bytes of unknown origin (USA 0x805063AC, the same 0x1C
 *   zero bytes seen after the axes in TMovieManager, DebugDispCapsule, HintRing and
 *   TVehicleCarMove). Those 0x1C bytes are not reproduced, so .rodata is 0x1C bytes shorter and
 *   fn_802E4C58 and fn_802E4F60 address their .rodata templates at offsets 0x1C lower than the
 *   original (instructions, registers and stack frames are otherwise identical; the other 17
 *   functions match 100%).
 * - This object also carries linker-discarded weak template instantiations absent from the
 *   original object: boost::weak_ptr/shared_ptr/bad_weak_ptr/std::exception and the
 *   Singleton<UnkManager_80117514> and Singleton<UnkObject_80051734> accessors/statics, plus the
 *   two weak <cmath> sqrtf doubles at the start of .sdata2 (pulled in by FrameRotationAxes.h). */
#include "Game/UnkManager_80117514.h"

/* Matching workaround: nothing here uses this header; it is included for its three axes, which
 * the original has at the start of this file's .rodata (USA (GUPE8P) 0x80506388). The header the
 * original file got them from is not known. Revisit when it is found. */
#include "Game/FrameRotationAxes.h"
#include "Game/Render.h"
#include "Game/Singleton.h"
#include "Game/Task.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkMessageData_80049E1C.h"
#include "Game/UnkObject_80051734.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_800396D0.h"
#include "Game/fn_80305BE8.h"
#include "Game/fn_803560C8.h"
#include "boost/shared_ptr.hpp"
#include "rw/rt2d.h"
#include "rw/rwcore.h"

namespace SaveCycle {

class MessageDrawTask : public Task {
  public:
    MessageDrawTask(Task *parent);
    virtual ~MessageDrawTask();
    virtual void Update();
};
CHECK_SIZEOF(MessageDrawTask, 0x28);

} // namespace SaveCycle

class UnkObject_802E5B74 {
  public:
    UnkObject_802E5B74();
    ~UnkObject_802E5B74();

    /* 0x00 */ boost::weak_ptr<UnkMessageData_80049E1C> m_message;
    /* 0x08 */ s32 field_0x8;
    /* 0x0C */ s32 field_0xC;
    /* 0x10 */ s32 field_0x10;
    /* 0x14 */ s32 field_0x14;
    /* 0x18 */ float field_0x18;
    /* 0x1C */ s32 field_0x1C;
    /* 0x20 */ float field_0x20;
    /* 0x24 */ float field_0x24;
    /* 0x28 */ SaveCycle::MessageDrawTask *field_0x28;
    /* 0x2C */ s32 field_0x2C;
    /* 0x30 */ s32 field_0x30;
    /* 0x34 */ s32 field_0x34;
};
CHECK_SIZEOF(UnkObject_802E5B74, 0x38);

/* Per-message table entry at USA (GUPE8P) 0x805063C8 (0x4B entries; struct name inferred). */
struct UnkSaveMessageEntry {
    /* 0x00 */ s32 field_0x0;
    /* 0x04 */ s32 field_0x4;
    /* 0x08 */ s32 field_0x8;
    /* 0x0C */ s32 field_0xC;
    /* 0x10 */ s32 field_0x10[3];
    /* 0x1C */ const s32 *field_0x1C;
    /* 0x20 */ s32 field_0x20;
};
CHECK_SIZEOF(UnkSaveMessageEntry, 0x24);

static s32 s_customResults[4][3] = {
    {2, 1, 3},
    {2, 3, 1},
    {1, 3, 2},
    {3, 2, 1},
};

static s32 s_defaultResults[3] = {1, 2, 3};

static const UnkSaveMessageEntry s_entries[0x4B] = {
    {0x177C, 0, 0, 0, {0x0000, 0x0000, 0x0000}, NULL, 0},
    {0x178A, 2, 0, 2, {0x17A6, 0x179B, 0x0000}, s_defaultResults, 0},
    {0x177E, 2, 0, 2, {0x17A6, 0x179B, 0x0000}, s_defaultResults, 0},
    {0x177F, 2, 0, 2, {0x179F, 0x17A0, 0x0000}, s_defaultResults, 0},
    {0x1780, 2, 0, 2, {0x17A6, 0x179B, 0x0000}, s_defaultResults, 0},
    {0x1781, 3, 0, 2, {0x17A6, 0x179B, 0x179D}, s_defaultResults, 0},
    {0x1782, 3, 0, 2, {0x17A6, 0x179B, 0x179D}, s_defaultResults, 0},
    {0x177D, 2, 0, 2, {0x179C, 0x179B, 0x0000}, s_defaultResults, 0},
    {0x1784, 2, 0, 2, {0x17A6, 0x179B, 0x0000}, s_defaultResults, 0},
    {0x1785, 2, 0, 2, {0x17A6, 0x179B, 0x0000}, s_defaultResults, 0},
    {0x1786, 2, 0, 2, {0x179F, 0x17A0, 0x0000}, s_defaultResults, 0},
    {0x177E, 2, 0, 2, {0x179C, 0x179B, 0x0000}, s_defaultResults, 0},
    {0x1788, 2, 0, 2, {0x179F, 0x17A0, 0x0000}, s_defaultResults, 0},
    {0x1789, 2, 0, 2, {0x17A3, 0x179B, 0x0000}, s_defaultResults, 0},
    {0x1780, 2, 0, 2, {0x179C, 0x179B, 0x0000}, s_defaultResults, 0},
    {0x1781, 3, 0, 2, {0x179C, 0x179B, 0x179D}, s_defaultResults, 0},
    {0x178C, 2, 0, 2, {0x17A3, 0x179B, 0x0000}, s_defaultResults, 0},
    {0x1786, 2, 0, 2, {0x17A3, 0x179B, 0x0000}, s_defaultResults, 0},
    {0x178E, 2, 0, 2, {0x17A3, 0x179B, 0x0000}, s_defaultResults, 0},
    {0x1782, 3, 0, 2, {0x179C, 0x179B, 0x179D}, s_defaultResults, 0},
    {0x178B, 3, 0, 2, {0x17A3, 0x179B, 0x179E}, s_defaultResults, 0},
    {0x1787, 2, 0, 2, {0x179C, 0x179B, 0x0000}, s_defaultResults, 0},
    {0x1785, 2, 0, 2, {0x179C, 0x179B, 0x0000}, s_defaultResults, 0},
    {0x1793, 0, 0, 0, {0x0000, 0x0000, 0x0000}, NULL, 0},
    {0x1594, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x1595, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x1596, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x1597, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x1598, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x1599, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x1794, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x1795, 2, 0, 2, {0x179C, 0x179B, 0x0000}, s_defaultResults, 0},
    {0x1796, 0, 0, 0, {0x0000, 0x0000, 0x0000}, NULL, 0},
    {0x1797, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x1798, 0, 0, 0, {0x0000, 0x0000, 0x0000}, NULL, 0},
    {0x1799, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x179A, 2, 0, 2, {0x17A7, 0x179B, 0x0000}, s_defaultResults, 0},
    {0x17BD, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x17BF, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x178B, 3, 0, 2, {0x179C, 0x179B, 0x179E}, s_defaultResults, 0},
    {0x178D, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x1782, 3, 0, 2, {0x17A3, 0x179B, 0x179D}, s_defaultResults, 0},
    {0x1783, 2, 1, 2, {0x179F, 0x17A0, 0x0000}, s_defaultResults, 0},
    {0x179D, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x179E, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x17A9, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x178B, 2, 0, 2, {0x17A3, 0x179B, 0x0000}, s_defaultResults, 0},
    {0x178B, 3, 0, 2, {0x17A7, 0x179B, 0x179E}, s_defaultResults, 0},
    {0x17A9, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x17AA, 3, 0, 2, {0x179C, 0x179B, 0x17A1}, s_defaultResults, 0},
    {0x1781, 3, 0, 2, {0x17A3, 0x179B, 0x179D}, s_defaultResults, 0},
    {0x1791, 0, 0, 0, {0x0000, 0x0000, 0x0000}, NULL, 0},
    {0x1792, 2, 0, 2, {0x17A3, 0x179B, 0x0000}, s_defaultResults, 0},
    {0x1572, 2, 0, 2, {0x179F, 0x17A0, 0x0000}, s_defaultResults, 0},
    {0x1576, 0, 0, 0, {0x0000, 0x0000, 0x0000}, NULL, 0},
    {0x1577, 2, 1, 1, {0x179F, 0x17A0, 0x0000}, &s_customResults[0][0], 0},
    {0x1578, 2, 1, 1, {0x179F, 0x17A0, 0x0000}, &s_customResults[0][0], 0},
    {0x1579, 2, 1, 1, {0x179F, 0x17A0, 0x0000}, &s_customResults[0][0], 0},
    {0x15AE, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x15AF, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x15B0, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x15B1, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x15B2, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x15B3, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x15B4, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x15B5, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x15B6, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x15B7, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x15B8, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x1598, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x1598, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x1598, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x1598, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x15E4, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
    {0x17AB, 1, 0, 1, {0x17A1, 0x0000, 0x0000}, &s_customResults[0][0], 0},
};

static float s_basePos[2] = {0.61f, 0.5f};
static float s_textOffset[2] = {0.0f, 0.1f};
static RwRGBA s_textColor = {0xC0, 0xC0, 0xC0, 0xFF};
static RwRGBA s_unselectedColor = {0x80, 0x80, 0x80, 0xFF};
static RwRGBA s_selectedColor = {0xFF, 0xFF, 0x00, 0xFF};
static RwRGBA s_backdropColor = {0x00, 0x00, 0x00, 0xA0};
static RwRGBA s_boxColor = {0x00, 0x00, 0x50, 0xDC};
static RwRGBA s_borderColor = {0x10, 0x10, 0x80, 0xDC};
static RwRGBA s_outerLineColor = {0x00, 0x00, 0x10, 0xDC};
static RwRGBA s_innerLineColor = {0x30, 0x30, 0xC8, 0xDC};

typedef Sonicteam::System::Singleton<UnkManager_80117514,
                                     Sonicteam::System::CreateStatic<UnkManager_80117514> >
    UnkManagerSingleton_80117514;

extern "C" {
void fn_802E4C58(const UnkObject_802E5B74 *state);
void fn_802E4F60(UnkObject_802E5B74 *state);
void fn_802E5220(UnkObject_802E5B74 *state);
void fn_802E5570(UnkManager_80117514 *manager);
void fn_802E56D4(UnkManager_80117514 *manager);
}

void SaveCycle::MessageDrawTask::Update() {
    fn_802E56D4(UnkManagerSingleton_80117514::Instance());
    fn_802E5570(UnkManagerSingleton_80117514::Instance());
}

SaveCycle::MessageDrawTask::~MessageDrawTask() {}

UnkObject_802E5B74::UnkObject_802E5B74()
    : field_0x8(-1), field_0xC(-2), field_0x14(0), field_0x18(0.0f), field_0x1C(0),
      field_0x20(0.0f), field_0x24(0.0f), field_0x28(NULL), field_0x2C(1) {}

UnkManager_80117514::UnkManager_80117514() {
    field_0x0 = new UnkObject_802E5B74();
}

UnkObject_802E5B74::~UnkObject_802E5B74() {
    if (field_0x28 != NULL) {
        field_0x28->m_flags |= 1;
        field_0x28 = NULL;
    }
}

UnkManager_80117514::~UnkManager_80117514() {
    if (field_0x0 != NULL) {
        delete field_0x0;
        field_0x0 = NULL;
    }
}

SaveCycle::MessageDrawTask::MessageDrawTask(Task *parent) : Task(parent) {
    m_name = "SaveMessageDrawTask";
    m_flags |= 0x100;
}

extern "C" void fn_802E59A0(UnkManager_80117514 *manager) {
    if (manager->field_0x0->field_0x28 == NULL) {
        manager->field_0x0->field_0x28 =
            new SaveCycle::MessageDrawTask(fn_80046178()->m_levels[16]);
    }
}

extern "C" void fn_802E597C(UnkManager_80117514 *manager,
                            const boost::weak_ptr<UnkMessageData_80049E1C> &message) {
    manager->field_0x0->m_message = message;
}

extern "C" void fn_802E5958(UnkManager_80117514 *manager) {
    manager->field_0x0->m_message.reset();
}

extern "C" int fn_802E58B4(UnkManager_80117514 *manager, int id, int arg2, int arg3) {
    int result = 0;
    if (id >= 0x45 && id <= 0x48) {
        manager->field_0x0->field_0x8 = id;
        manager->field_0x0->field_0x30 = arg2;
        manager->field_0x0->field_0x34 = arg3;
    } else if (manager->field_0x0->field_0x8 != manager->field_0x0->field_0xC) {
        manager->field_0x0->field_0x8 = id;
        manager->field_0x0->field_0x30 = arg2;
        manager->field_0x0->field_0x34 = arg3;
    }

    const UnkSaveMessageEntry *entry = &s_entries[id];
    if (entry->field_0x4 > 0 || entry->field_0x20 != 0) {
        if (manager->field_0x0->field_0xC == id) {
            result = manager->field_0x0->field_0x14;
        }
    } else {
        result = 2;
    }
    return result;
}

extern "C" void fn_802E585C(UnkManager_80117514 *manager, int id, int arg2, int arg3) {
    if (id >= 0x45 && id <= 0x48) {
        manager->field_0x0->field_0x8 = id;
        manager->field_0x0->field_0x30 = arg2;
        manager->field_0x0->field_0x34 = arg3;
    } else if (manager->field_0x0->field_0x8 != manager->field_0x0->field_0xC) {
        manager->field_0x0->field_0x8 = id;
        manager->field_0x0->field_0x30 = arg2;
        manager->field_0x0->field_0x34 = arg3;
    }
}

extern "C" void fn_802E582C(UnkManager_80117514 *manager) {
    UnkObject_802E5B74 *state = manager->field_0x0;
    state->field_0x8 = -1;
    state->field_0xC = -2;
    state->field_0x2C = 1;
    state->field_0x18 = 0.0f;
    state->field_0x1C = 0;
}

extern "C" bool fn_802E5810(UnkManager_80117514 *manager) {
    return manager->field_0x0->field_0x18 == 0.0f;
}

extern "C" void fn_802E56D4(UnkManager_80117514 *manager) {
    fn_802E5220(manager->field_0x0);
    UnkObject_802E5B74 *state = manager->field_0x0;
    if (state->field_0x2C == 0) {
        if (state->field_0x24 <= 0.5f && state->field_0x18 <= 0.0f) {
            return;
        }
        if (state->field_0x18 < 1.0f) {
#if defined(VERSION_GUPE8P)
            float dt = lbl_8057D6A0.field_0xC.field_0x14;
#else
            float dt = lbl_8057D6A0.field_0xC.field_0xC;
#endif
            if (dt <= 0.0f) {
                dt = 1.0f / 60.0f;
            }
            state->field_0x18 += dt / 0.3f;
            if (state->field_0x18 > 1.0f) {
                state->field_0x18 = 1.0f;
            }
        }
    } else {
        if (state->field_0x1C <= 0) {
            if (state->field_0x18 > 0.0f) {
#if defined(VERSION_GUPE8P)
                float dt = lbl_8057D6A0.field_0xC.field_0x14;
#else
                float dt = lbl_8057D6A0.field_0xC.field_0xC;
#endif
                if (dt <= 0.0f) {
                    dt = 1.0f / 60.0f;
                }
                state->field_0x18 -= dt / 0.3f;
                if (state->field_0x18 < 0.0f) {
                    state->field_0x18 = 0.0f;
                }
            } else {
                state->field_0xC = -2;
            }
        } else {
            state->field_0x1C--;
        }
    }
}

extern "C" void fn_802E5570(UnkManager_80117514 *manager) {
    if (manager->field_0x0->field_0x18 > 0.0f) {
        fn_802E4C58(manager->field_0x0);
    }

    if (manager->field_0x0->field_0x8 >= 0) {
        const UnkSaveMessageEntry *entry = &s_entries[manager->field_0x0->field_0x8];
        if (manager->field_0x0->field_0x8 != manager->field_0x0->field_0xC) {
            manager->field_0x0->field_0xC = manager->field_0x0->field_0x8;
            manager->field_0x0->field_0x10 = entry->field_0x8;
            manager->field_0x0->field_0x14 = 0;
            manager->field_0x0->field_0x20 = 1.5f;
            manager->field_0x0->field_0x2C = 0;
            if (manager->field_0x0->field_0x34 != 0) {
                manager->field_0x0->field_0x24 = 0.0f;
            } else {
                manager->field_0x0->field_0x24 = 0.5f;
            }
        }
    } else {
        if (manager->field_0x0->field_0x2C == 0) {
            if (manager->field_0x0->field_0x24 <= 0.5f && manager->field_0x0->field_0x18 <= 0.0f) {
                manager->field_0x0->field_0x2C = 1;
                manager->field_0x0->field_0x1C = 0;
            } else if (manager->field_0x0->field_0x20 < 0.0f) {
                manager->field_0x0->field_0x2C = 1;
                manager->field_0x0->field_0x1C = 3;
            }
        } else {
            manager->field_0x0->field_0x8 = -1;
            manager->field_0x0->field_0xC = -2;
            return;
        }
    }

    fn_802E4F60(manager->field_0x0);
    manager->field_0x0->field_0x8 = -1;
}

/* Inferred inline helpers for UnkObject_80051734 pad-button tests (names inferred): writing the
 * TestPadBit checks directly in fn_802E5220 (even with "== 1"/"== 2") leaves 9 instruction/register
 * diffs, and inlining TestPadMask avoids duplicating the three-branch mask check while preserving
 * the exact register allocation and branch order of fn_802E5220. */
static inline bool TestPadMask(UnkObject_80051734 *input, u32 pad, u32 mask) {
    u32 padState = input->field_0x28[pad].field_0x8;
    if ((mask & padState) == mask) {
        return true;
    }
    u32 low = mask & 0x3C0;
    if (low != 0 && (low & padState) == low) {
        return true;
    }
    u32 high = mask & 0x3C0000;
    if (high != 0 && (high & padState) == high) {
        return true;
    }
    return false;
}

static inline bool TestPadBit(UnkObject_80051734 *input, u32 pad, u32 mask) {
    return (input->field_0x28[pad].field_0x8 & mask) == mask;
}

extern "C" void fn_802E5220(UnkObject_802E5B74 *state) {
    if (state->field_0x18 < 1.0f || state->field_0x8 < 0 || state->field_0x2C != 0) {
        return;
    }

    const UnkSaveMessageEntry *entry = &s_entries[state->field_0xC];
    state->field_0x14 = 0;
    if (entry->field_0x4 > 0) {
        if (fn_80356260(1, state->field_0x30)) {
            state->field_0x14 = entry->field_0x1C[state->field_0x10];
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE003, 0, NULL);
        } else if (entry->field_0xC != 0 && entry->field_0x4 > 1) {
            u32 masks[2][4] = {
                {0x00100100, 0x00200200, 0, 0},
                {0x00040040, 0x00080080, 0, 0},
            };
            if (TestPadMask(UnkObjectSingleton_80051734::Instance(), state->field_0x30,
                            masks[entry->field_0xC - 1][0])) {
                if (--state->field_0x10 < 0) {
                    state->field_0x10 = 0;
                } else {
                    fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE002, 0, NULL);
                }
            } else if (TestPadMask(UnkObjectSingleton_80051734::Instance(), state->field_0x30,
                                   masks[entry->field_0xC - 1][1])) {
                if (++state->field_0x10 >= entry->field_0x4) {
                    state->field_0x10 = entry->field_0x4 - 1;
                } else {
                    fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE002, 0, NULL);
                }
            }
        }
    } else if (entry->field_0x20 == 1) {
        if (TestPadBit(UnkObjectSingleton_80051734::Instance(), state->field_0x30, 1)) {
            state->field_0x14 = entry->field_0x1C[0];
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE003, 0, NULL);
        } else if (TestPadBit(UnkObjectSingleton_80051734::Instance(), state->field_0x30, 2)) {
            state->field_0x14 = entry->field_0x1C[1];
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE004, 0, NULL);
        }
    } else if (entry->field_0x20 == 2) {
        if (fn_80356260(0, state->field_0x30)) {
            state->field_0x14 = entry->field_0x1C[0];
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE003, 0, NULL);
        }
    }
}

extern "C" void fn_802E4F60(UnkObject_802E5B74 *state) {
#if defined(VERSION_GUPE8P)
    float dt = (lbl_8057D6A0.field_0xC.field_0x14 <= 1.0f / 60.0f)
                   ? (1.0f / 60.0f)
                   : lbl_8057D6A0.field_0xC.field_0x14;
#else
    float dt = (lbl_8057D6A0.field_0xC.field_0xC <= 1.0f / 60.0f)
                   ? (1.0f / 60.0f)
                   : lbl_8057D6A0.field_0xC.field_0xC;
#endif
    state->field_0x24 += dt;
    if (state->field_0x18 < 1.0f || state->field_0xC < 0) {
        return;
    }
    state->field_0x20 -= dt;

    boost::shared_ptr<UnkMessageData_80049E1C> message = state->m_message.lock();
    if (message.get() != NULL) {
        Rt2dBrush *brush = message->m_brush;
        const UnkSaveMessageEntry *entry = &s_entries[state->field_0xC];
        fn_80470694(brush, &s_textColor, &s_textColor, &s_textColor, &s_textColor);
        message->field_0x70 = 2;
        message->field_0x64 = 0.05f;
        fn_80049BC0(message.get(), entry->field_0x0, 1, 0, NULL, s_basePos[0] + s_textOffset[0],
                    s_basePos[1] + s_textOffset[1], 0);

        if (entry->field_0x4 > 0 && entry->field_0x10[0] >= 0) {
            float x;
            float dx;
            float y;
            float dy;
            s32 countIdx = entry->field_0x4 - 1;
            if (entry->field_0xC == 1) {
                static const float kHorizOffsets[3][2] = {
                    {0.0f, 0.2f},
                    {-0.1f, 0.2f},
                    {-0.2f, 0.2f},
                };
                x = s_basePos[0] + kHorizOffsets[countIdx][0];
                dx = kHorizOffsets[countIdx][1];
                y = s_basePos[1] - 0.2f;
                dy = 0.0f;
            } else if (entry->field_0xC == 2) {
                x = s_basePos[0];
                dx = 0.0f;
                if (fn_80305BE8() == 0) {
                    static const float kVertOffsets[3][2] = {
                        {-0.18f, -0.08f},
                        {-0.17f, -0.08f},
                        {-0.15f, -0.06f},
                    };
                    y = s_basePos[1] + kVertOffsets[countIdx][0];
                    dy = kVertOffsets[countIdx][1];
                }
#if defined(VERSION_GUPP8P)
                else {
                    static const float kVertOffsetsPal[3][2] = {
                        {-0.16f, -0.08f},
                        {-0.15f, -0.07f},
                        {-0.13f, -0.05f},
                    };
                    y = s_basePos[1] + kVertOffsetsPal[countIdx][0];
                    dy = kVertOffsetsPal[countIdx][1];
                }
#endif
            }

            for (s32 i = 0; i < entry->field_0x4; ++i) {
                if (i != state->field_0x10) {
                    fn_80470694(brush, &s_unselectedColor, &s_unselectedColor, &s_unselectedColor,
                                &s_unselectedColor);
                } else {
                    fn_80470694(brush, &s_selectedColor, &s_selectedColor, &s_selectedColor,
                                &s_selectedColor);
                }
                fn_80049BC0(message.get(), entry->field_0x10[i], 1, 0, NULL, x, y, 0);
                x += dx;
                y += dy;
            }
            fn_80470694(brush, &s_textColor, &s_textColor, &s_textColor, &s_textColor);
        }
    }
}

extern "C" void fn_802E4C58(const UnkObject_802E5B74 *state) {
    s32 width = static_cast<u32>(299.0f * state->field_0x18);
    s32 left = 0x140 - width;
    s32 top = 0x46;
    s32 height = 0x14A;

    RwRaster *fb = lbl_805F15B4->curCamera->frameBuffer;
    RwRect backdropRect = {
        0,
        0,
        fb->width,
        fb->height,
    };
    fn_800396D0(&backdropRect, &s_backdropColor, NULL);

    width *= 2;
    RwRect boxRect = {
        left + 5,
        top + 5,
        width - 10,
        height - 10,
    };
    fn_800396D0(&boxRect, &s_boxColor, NULL);

    RwRect borderRects[4] = {
        {left, top, 4, height},
        {left + width - 4, top, 4, height},
        {left + 4, top, width - 8, 4},
        {left + 4, top + (height - 4), width - 8, 4},
    };
    fn_800396D0(&borderRects[0], &s_borderColor, NULL);
    fn_800396D0(&borderRects[1], &s_borderColor, NULL);
    fn_800396D0(&borderRects[2], &s_borderColor, NULL);
    fn_800396D0(&borderRects[3], &s_borderColor, NULL);

    u32 pts[5][2] = {
        {boxRect.x - 1, boxRect.y + boxRect.h}, {boxRect.x - 1, boxRect.y - 1},
        {boxRect.x + boxRect.w, boxRect.y - 1}, {boxRect.x + boxRect.w, boxRect.y + boxRect.h},
        {boxRect.x - 1, boxRect.y + boxRect.h},
    };

    RwIm2DVertex verts[5];
    float nearZ = RwIm2DGetNearScreenZ();
    for (int i = 0; i < 5; ++i) {
        verts[i].x = static_cast<float>(pts[i][0]);
        verts[i].y = static_cast<float>(pts[i][1]);
        verts[i].z = nearZ;
        verts[i].emissiveColor = s_outerLineColor;
    }
    RwIm2DRenderPrimitive(rwPRIMTYPEPOLYLINE, &verts[0], 3);

    for (int i = 0; i < 5; ++i) {
        verts[i].emissiveColor = s_innerLineColor;
    }
    RwIm2DRenderPrimitive(rwPRIMTYPEPOLYLINE, &verts[2], 3);
}
