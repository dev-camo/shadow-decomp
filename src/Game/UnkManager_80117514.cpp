/* SaveCycle::MessageDrawTask (class name from RTTI, task name "SaveMessageDrawTask") and
 * UnkManager_80117514 (placeholder file/class name; original filename unknown). Definitions are
 * in reverse address order (-inline deferred). */
#include "Game/UnkManager_80117514.h"

/* Matching workaround: nothing here uses these two headers; they are included for the three axes
 * and the zero templates that the original has at the start of this file's .rodata (USA (GUPE8P)
 * 0x80506388 and 0x805063AC). The header the original file got them from is not known. Revisit
 * when it is found. */
#include "Game/FrameRotationAxes.h"
#include "Game/ToRwV3d.h"
#include "Game/Render.h"
#include "Game/Singleton.h"
#include "Game/Task.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/TMessageDisp.h"
#include "Game/UnkObject_80051734.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_800396D0.h"
#include "Game/fn_80305BE8.h"
#include "Game/fn_803560C8.h"
#include "boost/shared_ptr.hpp"
#include "rw/rt2d.h"
#include "rw/rwcore.h"

typedef Sonicteam::System::Singleton<UnkManager_80117514,
                                     Sonicteam::System::CreateStatic<UnkManager_80117514> >
    UnkManagerSingleton_80117514;

extern "C" {
void fn_802E5570(UnkManager_80117514 *manager);
void fn_802E56D4(UnkManager_80117514 *manager);
}

namespace SaveCycle {

class MessageDrawTask : public Task {
  public:
    MessageDrawTask(Task *parent) : Task(parent) {
        m_name = "SaveMessageDrawTask";
        SetUpdateWhilePaused();
    }
    virtual ~MessageDrawTask() {}
    virtual void Update(float dt) {
        fn_802E56D4(UnkManagerSingleton_80117514::Instance());
        fn_802E5570(UnkManagerSingleton_80117514::Instance());
    }
};
CHECK_SIZEOF(MessageDrawTask, 0x28);

} // namespace SaveCycle

/* The message that the save system shows (placeholder class name after its constructor at USA
 * (GUPE8P) 0x802E5B74; the member names are inferred from their use). */
class UnkObject_802E5B74 {
  public:
    UnkObject_802E5B74()
        : m_requestedId(-1), m_currentId(-2), m_result(0), m_fade(0.0f), m_closeDelay(0),
          m_minTime(0.0f), m_time(0.0f), m_drawTask(NULL), m_isClosing(1) {}

    ~UnkObject_802E5B74() {
        if (m_drawTask != NULL) {
            m_drawTask->Finish();
            m_drawTask = NULL;
        }
    }

    void fn_802E5220();
    void UpdateFade();
    void fn_802E4F60();
    void fn_802E4C58() const;
    void Reset();

    /* 0x00 */ boost::weak_ptr<TMessageDisp> m_message;
    /* The message asked for since the last frame, or -1. */
    /* 0x08 */ s32 m_requestedId;
    /* The message that is shown, or -2. */
    /* 0x0C */ s32 m_currentId;
    /* 0x10 */ s32 m_selected;
    /* The chosen option's word of the entry's results, 0 while there is none. */
    /* 0x14 */ s32 m_result;
    /* 0 to 1; the options can be used at 1. */
    /* 0x18 */ float m_fade;
    /* Calls to wait before the fade-out. */
    /* 0x1C */ s32 m_closeDelay;
    /* Seconds for which the message stays at least, once it is shown completely. */
    /* 0x20 */ float m_minTime;
    /* Seconds since the message was asked for; starts at 0.5 for one without a delay. */
    /* 0x24 */ float m_time;
    /* 0x28 */ SaveCycle::MessageDrawTask *m_drawTask;
    /* 0x2C */ s32 m_isClosing;
    /* 0x30 */ s32 m_pad;
    /* The message fades in only after 0.5 seconds. */
    /* 0x34 */ s32 m_isDelayed;
};
CHECK_SIZEOF(UnkObject_802E5B74, 0x38);

/* A message and its options (placeholder struct name; the member names are inferred from their
 * use). The 0x4B entries stand at USA (GUPE8P) 0x805063C8. */
struct UnkSaveMessageEntry {
    /* 0x00 */ s32 textId;
    /* 0x04 */ s32 optionCount;
    /* 0x08 */ s32 defaultOption;
    /* 1: side by side, 2: one below the other */
    /* 0x0C */ s32 optionLayout;
    /* 0x10 */ s32 optionTextIds[3];
    /* 0x1C */ const s32 *results;
    /* How a message without options is answered (0 in every entry: not at all). */
    /* 0x20 */ s32 answerMode;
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
static RwRGBA s_topLeftEdgeColor = {0x00, 0x00, 0x10, 0xDC};
static RwRGBA s_bottomRightEdgeColor = {0x30, 0x30, 0xC8, 0xDC};

UnkManager_80117514::UnkManager_80117514() {
    m_state = new UnkObject_802E5B74();
}

UnkManager_80117514::~UnkManager_80117514() {
    if (m_state != NULL) {
        delete m_state;
        m_state = NULL;
    }
}

extern "C" void fn_802E59A0(UnkManager_80117514 *manager) {
    if (manager->m_state->m_drawTask == NULL) {
        manager->m_state->m_drawTask =
            new SaveCycle::MessageDrawTask(UnkLayerManager_80046178::Instance()->GetLevel(16));
    }
}

extern "C" void fn_802E597C(UnkManager_80117514 *manager,
                            const boost::weak_ptr<TMessageDisp> &message) {
    manager->m_state->m_message = message;
}

extern "C" void fn_802E5958(UnkManager_80117514 *manager) {
    manager->m_state->m_message.reset();
}

extern "C" int fn_802E58B4(UnkManager_80117514 *manager, int id, int pad, int isDelayed) {
    int result = 0;
    fn_802E585C(manager, id, pad, isDelayed);

    const UnkSaveMessageEntry *entry = &s_entries[id];
    if (entry->optionCount > 0 || entry->answerMode != 0) {
        if (manager->m_state->m_currentId == id) {
            result = manager->m_state->m_result;
        }
    } else {
        result = 2;
    }
    return result;
}

extern "C" void fn_802E585C(UnkManager_80117514 *manager, int id, int pad, int isDelayed) {
    if (id >= 0x45 && id <= 0x48) {
        manager->m_state->m_requestedId = id;
        manager->m_state->m_pad = pad;
        manager->m_state->m_isDelayed = isDelayed;
    } else if (manager->m_state->m_requestedId != manager->m_state->m_currentId) {
        manager->m_state->m_requestedId = id;
        manager->m_state->m_pad = pad;
        manager->m_state->m_isDelayed = isDelayed;
    }
}

extern "C" void fn_802E582C(UnkManager_80117514 *manager) {
    manager->m_state->Reset();
}

extern "C" bool fn_802E5810(UnkManager_80117514 *manager) {
    return manager->m_state->m_fade == 0.0f;
}

extern "C" void fn_802E56D4(UnkManager_80117514 *manager) {
    manager->m_state->fn_802E5220();
    manager->m_state->UpdateFade();
}

extern "C" void fn_802E5570(UnkManager_80117514 *manager) {
    if (manager->m_state->m_fade > 0.0f) {
        manager->m_state->fn_802E4C58();
    }

    if (manager->m_state->m_requestedId >= 0) {
        const UnkSaveMessageEntry *entry = &s_entries[manager->m_state->m_requestedId];
        if (manager->m_state->m_requestedId != manager->m_state->m_currentId) {
            manager->m_state->m_currentId = manager->m_state->m_requestedId;
            manager->m_state->m_selected = entry->defaultOption;
            manager->m_state->m_result = 0;
            manager->m_state->m_minTime = 1.5f;
            manager->m_state->m_isClosing = 0;
            if (manager->m_state->m_isDelayed != 0) {
                manager->m_state->m_time = 0.0f;
            } else {
                manager->m_state->m_time = 0.5f;
            }
        }
    } else {
        if (manager->m_state->m_isClosing == 0) {
            if (manager->m_state->m_time <= 0.5f && manager->m_state->m_fade <= 0.0f) {
                manager->m_state->m_isClosing = 1;
                manager->m_state->m_closeDelay = 0;
            } else if (manager->m_state->m_minTime < 0.0f) {
                manager->m_state->m_isClosing = 1;
                manager->m_state->m_closeDelay = 3;
            }
        } else {
            manager->m_state->m_requestedId = -1;
            manager->m_state->m_currentId = -2;
            return;
        }
    }

    manager->m_state->fn_802E4F60();
    manager->m_state->m_requestedId = -1;
}

void UnkObject_802E5B74::fn_802E5220() {
    if (m_fade < 1.0f || m_requestedId < 0 || m_isClosing != 0) {
        return;
    }

    const UnkSaveMessageEntry *entry = &s_entries[m_currentId];
    m_result = 0;
    if (entry->optionCount > 0) {
        if (fn_80356260(1, m_pad)) {
            m_result = entry->results[m_selected];
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE003, 0, NULL);
        } else if (entry->optionLayout != 0 && entry->optionCount > 1) {
            u32 masks[2][4] = {
                {0x00100100, 0x00200200, 0, 0},
                {0x00040040, 0x00080080, 0, 0},
            };
            if (UnkObjectSingleton_80051734::Instance()->TestPadMask(
                    m_pad, masks[entry->optionLayout - 1][0])) {
                if (--m_selected < 0) {
                    m_selected = 0;
                } else {
                    fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE002, 0, NULL);
                }
            } else if (UnkObjectSingleton_80051734::Instance()->TestPadMask(
                           m_pad, masks[entry->optionLayout - 1][1])) {
                if (++m_selected >= entry->optionCount) {
                    m_selected = entry->optionCount - 1;
                } else {
                    fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE002, 0, NULL);
                }
            }
        }
    } else if (entry->answerMode == 1) {
        if ((UnkObjectSingleton_80051734::Instance()->GetPressedButtons(m_pad) & 1) == 1) {
            m_result = entry->results[0];
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE003, 0, NULL);
        } else if ((UnkObjectSingleton_80051734::Instance()->GetPressedButtons(m_pad) & 2) == 2) {
            m_result = entry->results[1];
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE004, 0, NULL);
        }
    } else if (entry->answerMode == 2) {
        if (fn_80356260(0, m_pad)) {
            m_result = entry->results[0];
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE003, 0, NULL);
        }
    }
}

/* Moves the message's fade on (name inferred). While the message is shown (m_isClosing is 0) it
 * fades in within 0.3 seconds, once the delay in m_time is over. Otherwise it waits m_closeDelay
 * calls, fades out and gives the message up. The compiler expanded it in fn_802E56D4; the PS2
 * release (SLUS-21261) has it at 0x60A820 and the North American Xbox release at 0x2A5720. */
void UnkObject_802E5B74::UpdateFade() {
    if (m_isClosing == 0) {
        if (m_time <= 0.5f && m_fade <= 0.0f) {
            return;
        }
        if (m_fade < 1.0f) {
#if defined(VERSION_GUPE8P)
            float dt = lbl_8057D6A0.field_0xC.field_0x14;
#else
            float dt = lbl_8057D6A0.field_0xC.field_0xC;
#endif
            if (dt <= 0.0f) {
                dt = 1.0f / 60.0f;
            }
            m_fade += dt / 0.3f;
            if (m_fade > 1.0f) {
                m_fade = 1.0f;
            }
        }
    } else if (m_closeDelay <= 0) {
        if (m_fade > 0.0f) {
#if defined(VERSION_GUPE8P)
            float dt = lbl_8057D6A0.field_0xC.field_0x14;
#else
            float dt = lbl_8057D6A0.field_0xC.field_0xC;
#endif
            if (dt <= 0.0f) {
                dt = 1.0f / 60.0f;
            }
            m_fade -= dt / 0.3f;
            if (m_fade < 0.0f) {
                m_fade = 0.0f;
            }
        } else {
            m_currentId = -2;
        }
    } else {
        m_closeDelay--;
    }
}

void UnkObject_802E5B74::fn_802E4F60() {
#if defined(VERSION_GUPE8P)
    float dt = (lbl_8057D6A0.field_0xC.field_0x14 <= 1.0f / 60.0f)
                   ? (1.0f / 60.0f)
                   : lbl_8057D6A0.field_0xC.field_0x14;
#else
    float dt = (lbl_8057D6A0.field_0xC.field_0xC <= 1.0f / 60.0f)
                   ? (1.0f / 60.0f)
                   : lbl_8057D6A0.field_0xC.field_0xC;
#endif
    m_time += dt;
    if (m_fade < 1.0f || m_currentId < 0) {
        return;
    }
    m_minTime -= dt;

    boost::shared_ptr<TMessageDisp> message = m_message.lock();
    if (message.get() != NULL) {
        Rt2dBrush *brush = message->m_brush;
        const UnkSaveMessageEntry *entry = &s_entries[m_currentId];
        Rt2dBrushSetRGBA(brush, &s_textColor, &s_textColor, &s_textColor, &s_textColor);
        message->field_0x70 = 2;
        message->field_0x64 = 0.05f;
        fn_80049BC0(message.get(), entry->textId, 1, 0, NULL, s_basePos[0] + s_textOffset[0],
                    s_basePos[1] + s_textOffset[1], 0);

        if (entry->optionCount > 0 && entry->optionTextIds[0] >= 0) {
            /* Preconditions: every shipped entry in s_entries with options has optionLayout 1 or
             * 2, and fn_80305BE8() returns 0 outside PAL, so x, dx, y and dy are always assigned
             * before the option loop below. */
            float x;
            float dx;
            float y;
            float dy;
            s32 countIdx = entry->optionCount - 1;
            if (entry->optionLayout == 1) {
                static const float kHorizOffsets[3][2] = {
                    {0.0f, 0.2f},
                    {-0.1f, 0.2f},
                    {-0.2f, 0.2f},
                };
                x = s_basePos[0] + kHorizOffsets[countIdx][0];
                dx = kHorizOffsets[countIdx][1];
                y = s_basePos[1] - 0.2f;
                dy = 0.0f;
            } else if (entry->optionLayout == 2) {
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

            for (s32 i = 0; i < entry->optionCount; ++i) {
                if (i != m_selected) {
                    Rt2dBrushSetRGBA(brush, &s_unselectedColor, &s_unselectedColor,
                                     &s_unselectedColor, &s_unselectedColor);
                } else {
                    Rt2dBrushSetRGBA(brush, &s_selectedColor, &s_selectedColor, &s_selectedColor,
                                     &s_selectedColor);
                }
                fn_80049BC0(message.get(), entry->optionTextIds[i], 1, 0, NULL, x, y, 0);
                x += dx;
                y += dy;
            }
            Rt2dBrushSetRGBA(brush, &s_textColor, &s_textColor, &s_textColor, &s_textColor);
        }
    }
}

void UnkObject_802E5B74::fn_802E4C58() const {
    s32 width = static_cast<u32>(299 * m_fade);
    s32 left = 0x140 - width;
    s32 top = 0x46;
    s32 height = 0x14A;

    RwRaster *fb = RwEngineInstance->curCamera->frameBuffer;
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
        verts[i].r = s_topLeftEdgeColor.red;
        verts[i].g = s_topLeftEdgeColor.green;
        verts[i].b = s_topLeftEdgeColor.blue;
        verts[i].a = s_topLeftEdgeColor.alpha;
    }
    RwIm2DRenderPrimitive(rwPRIMTYPEPOLYLINE, &verts[0], 3);

    for (int i = 0; i < 5; ++i) {
        verts[i].r = s_bottomRightEdgeColor.red;
        verts[i].g = s_bottomRightEdgeColor.green;
        verts[i].b = s_bottomRightEdgeColor.blue;
        verts[i].a = s_bottomRightEdgeColor.alpha;
    }
    RwIm2DRenderPrimitive(rwPRIMTYPEPOLYLINE, &verts[2], 3);
}

/* Matching workaround: an inferred function (name inferred) that the compiler expanded in
 * fn_802E582C; no release has a copy. fn_802E582C loads the pointer to the state once, while its
 * neighbours load it for every member (the PS2 release (SLUS-21261, 0x60B050) and the North
 * American Xbox release (0x2A5BC0) do the same), and 0.0f is the first constant of the file (USA
 * (GUPE8P) 0x805F9168), so the file's last function used it. With these statements in fn_802E582C
 * it stands behind the 0.2f of fn_802E4F60. Revisit if a build that keeps the function turns up. */
void UnkObject_802E5B74::Reset() {
    m_requestedId = -1;
    m_currentId = -2;
    m_isClosing = 1;
    m_fade = 0.0f;
    m_closeDelay = 0;
}
