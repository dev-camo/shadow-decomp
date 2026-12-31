/* SaveCycle::MessageDrawTask (class name from RTTI, task name "SaveMessageDrawTask") and
 * SaveMessageManager (class, method and file names inferred). Definitions are
 * in reverse address order (-inline deferred). */
#include "Game/SaveCycle/SaveMessageManager.h"

/* Matching workaround: nothing here uses these two headers; they are included for the three axes
 * and the zero templates that the original has at the start of this file's .rodata (USA (GUPE8P)
 * 0x80506388 and 0x805063AC). The header the original file got them from is not known. Revisit
 * when it is found. */
#include "Game/Math/FrameRotationAxes.h"
#include "Game/Math/ToRwV3d.h"
#include "Game/System/Render.h"
#include "Game/System/Singleton.h"
#include "Game/System/Task.h"
#include "Game/GameState/GameState.h"
#include "Game/System/TMessageDisp.h"
#include "Game/Peripheral/GamePeripheral.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/System/DrawUtility.h"
#include "Game/Advertise/PalSel.h"
#include "Game/Peripheral/PadButtonSet.h"
#include "boost/shared_ptr.hpp"
#include "rw/rt2d.h"
#include "rw/rwcore.h"

using Sonicteam::System::Peripheral::PadState;

typedef Sonicteam::System::Singleton<SaveMessageManager,
                                     Sonicteam::System::CreateStatic<SaveMessageManager> >
    SaveMessageManagerSingleton;

namespace SaveCycle {

class MessageDrawTask : public Task {
  public:
    MessageDrawTask(Task *parent) : Task(parent) {
        m_name = "SaveMessageDrawTask";
        SetUpdateWhilePaused();
    }
    virtual ~MessageDrawTask() {}
    virtual void Update(float dt) {
        SaveMessageManagerSingleton::Instance()->Update();
        SaveMessageManagerSingleton::Instance()->Draw();
    }
};
CHECK_SIZEOF(MessageDrawTask, 0x28);

} // namespace SaveCycle

/* The message that the save system shows (class, member and method names inferred; constructor at
 * USA (GUPE8P) 0x802E5B74). */
class SaveMessageState {
  public:
    SaveMessageState()
        : m_requestedId(-1), m_currentId(-2), m_result(ANSWER_NONE), m_fade(0.0f), m_closeDelay(0),
          m_minTime(0.0f), m_time(0.0f), m_drawTask(NULL), m_isClosing(1) {}

    ~SaveMessageState() {
        if (m_drawTask) {
            m_drawTask->Finish();
            m_drawTask = NULL;
        }
    }

    void UpdateInput();
    void UpdateFade();
    void DrawMessage();
    void DrawWindow() const;
    void Reset();

    /* 0x00 */ boost::weak_ptr<TMessageDisp> m_message;
    /* The message asked for since the last frame, or -1. */
    /* 0x08 */ s32 m_requestedId;
    /* The message that is shown, or -2. */
    /* 0x0C */ s32 m_currentId;
    /* 0x10 */ s32 m_selected;
    /* The chosen option's answer from the entry's results. */
    /* 0x14 */ SaveMessageAnswer m_result;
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
CHECK_SIZEOF(SaveMessageState, 0x38);

/* A message and its options (struct and member names inferred from their use). The 0x4B entries
 * stand at USA (GUPE8P) 0x805063C8. */
struct SaveMessageEntry {
    /* 0x00 */ s32 textId;
    /* 0x04 */ s32 optionCount;
    /* 0x08 */ s32 defaultOption;
    /* 1: side by side, 2: one below the other */
    /* 0x0C */ s32 optionLayout;
    /* 0x10 */ s32 optionTextIds[3];
    /* 0x1C */ const SaveMessageAnswer *results;
    /* How the pad answers a message without options: 1 with A or B, 2 with START. 0 in every entry:
     * not at all, and PollMessage returns ANSWER_2 at once. */
    /* 0x20 */ s32 answerMode;
};
CHECK_SIZEOF(SaveMessageEntry, 0x24);

static SaveMessageAnswer s_customResults[4][3] = {
    {ANSWER_2, ANSWER_1, ANSWER_3},
    {ANSWER_2, ANSWER_3, ANSWER_1},
    {ANSWER_1, ANSWER_3, ANSWER_2},
    {ANSWER_3, ANSWER_2, ANSWER_1},
};

static SaveMessageAnswer s_defaultResults[3] = {ANSWER_1, ANSWER_2, ANSWER_3};

static const SaveMessageEntry s_entries[SAVE_MSG_COUNT] = {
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

SaveMessageManager::SaveMessageManager() {
    m_state = new SaveMessageState();
}

SaveMessageManager::~SaveMessageManager() {
    if (m_state) {
        delete m_state;
        m_state = NULL;
    }
}

void SaveMessageManager::CreateDrawTask() {
    if (!m_state->m_drawTask) {
        m_state->m_drawTask = new SaveCycle::MessageDrawTask(
            RenderLevelManager::Instance()->GetLevel(RenderLevel_Gindows));
    }
}

void SaveMessageManager::SetMessageDisp(boost::weak_ptr<TMessageDisp> message) {
    m_state->m_message = message;
}

void SaveMessageManager::ClearMessageDisp() {
    m_state->m_message.reset();
}

SaveMessageAnswer SaveMessageManager::PollMessage(SaveMessageId id, int pad, int isDelayed) {
    SaveMessageAnswer result = ANSWER_NONE;
    RequestMessage(id, pad, isDelayed);

    const SaveMessageEntry *entry = &s_entries[id];
    if (entry->optionCount > 0 || entry->answerMode != 0) {
        if (m_state->m_currentId == id) {
            result = m_state->m_result;
        }
    } else {
        result = ANSWER_2;
    }
    return result;
}

void SaveMessageManager::RequestMessage(SaveMessageId id, int pad, int isDelayed) {
    if (id >= SAVE_MSG_CONTROLLER_1_DISCONNECTED && id <= SAVE_MSG_CONTROLLER_4_DISCONNECTED) {
        m_state->m_requestedId = id;
        m_state->m_pad = pad;
        m_state->m_isDelayed = isDelayed;
    } else if (m_state->m_requestedId != m_state->m_currentId) {
        m_state->m_requestedId = id;
        m_state->m_pad = pad;
        m_state->m_isDelayed = isDelayed;
    }
}

void SaveMessageManager::HideImmediate() {
    m_state->Reset();
}

bool SaveMessageManager::IsHidden() {
    return m_state->m_fade == 0.0f;
}

void SaveMessageManager::Update() {
    m_state->UpdateInput();
    m_state->UpdateFade();
}

void SaveMessageManager::Draw() {
    if (m_state->m_fade > 0.0f) {
        m_state->DrawWindow();
    }

    if (m_state->m_requestedId >= 0) {
        const SaveMessageEntry *entry = &s_entries[m_state->m_requestedId];
        if (m_state->m_requestedId != m_state->m_currentId) {
            m_state->m_currentId = m_state->m_requestedId;
            m_state->m_selected = entry->defaultOption;
            m_state->m_result = ANSWER_NONE;
            m_state->m_minTime = 1.5f;
            m_state->m_isClosing = 0;
            if (m_state->m_isDelayed != 0) {
                m_state->m_time = 0.0f;
            } else {
                m_state->m_time = 0.5f;
            }
        }
    } else {
        if (m_state->m_isClosing == 0) {
            if (m_state->m_time <= 0.5f && m_state->m_fade <= 0.0f) {
                m_state->m_isClosing = 1;
                m_state->m_closeDelay = 0;
            } else if (m_state->m_minTime < 0.0f) {
                m_state->m_isClosing = 1;
                m_state->m_closeDelay = 3;
            }
        } else {
            m_state->m_requestedId = -1;
            m_state->m_currentId = -2;
            return;
        }
    }

    m_state->DrawMessage();
    m_state->m_requestedId = -1;
}

void SaveMessageState::UpdateInput() {
    if (m_fade < 1.0f || m_requestedId < 0 || m_isClosing != 0) {
        return;
    }

    const SaveMessageEntry *entry = &s_entries[m_currentId];
    m_result = ANSWER_NONE;
    if (entry->optionCount > 0) {
        if (IsButtonSetPressed(BUTTON_SET_DECIDE, m_pad)) {
            m_result = entry->results[m_selected];
            AudioManager::Instance()->Play(SE_SY03_OK, 0, NULL);
        } else if (entry->optionLayout != 0 && entry->optionCount > 1) {
            u32 masks[2][4] = {
                {PadState::DIRECTION_LEFT, PadState::DIRECTION_RIGHT, 0, 0},
                {PadState::DIRECTION_UP, PadState::DIRECTION_DOWN, 0, 0},
            };
            if (GamePeripheralSingleton::Instance()->IsPressed(m_pad,
                                                               masks[entry->optionLayout - 1][0])) {
                if (--m_selected < 0) {
                    m_selected = 0;
                } else {
                    AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, NULL);
                }
            } else if (GamePeripheralSingleton::Instance()->IsPressed(
                           m_pad, masks[entry->optionLayout - 1][1])) {
                if (++m_selected >= entry->optionCount) {
                    m_selected = entry->optionCount - 1;
                } else {
                    AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, NULL);
                }
            }
        }
    } else if (entry->answerMode == 1) {
        if (GamePeripheralSingleton::Instance()->IsPressed(m_pad, PadState::BUTTON_A)) {
            m_result = entry->results[0];
            AudioManager::Instance()->Play(SE_SY03_OK, 0, NULL);
        } else if (GamePeripheralSingleton::Instance()->IsPressed(m_pad, PadState::BUTTON_B)) {
            m_result = entry->results[1];
            AudioManager::Instance()->Play(SE_SY04_CANCEL, 0, NULL);
        }
    } else if (entry->answerMode == 2) {
        if (IsButtonSetPressed(BUTTON_SET_START, m_pad)) {
            m_result = entry->results[0];
            AudioManager::Instance()->Play(SE_SY03_OK, 0, NULL);
        }
    }
}

/* Moves the message's fade on (name inferred). While the message is shown (m_isClosing is 0) it
 * fades in within 0.3 seconds, once the delay in m_time is over. Otherwise it waits m_closeDelay
 * calls, fades out and gives the message up. The compiler expanded it in
 * SaveMessageManager::Update; the PS2 release (SLUS-21261) has it at 0x60A820 and the North
 * American Xbox release at 0x2A5720. */
void SaveMessageState::UpdateFade() {
    if (m_isClosing == 0) {
        if (m_time <= 0.5f && m_fade <= 0.0f) {
            return;
        }
        if (m_fade < 1.0f) {
#if defined(VERSION_GUPE8P)
            float dt = g_gameState.frameTime.character.time;
#else
            float dt = g_gameState.frameTime.play.time;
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
            float dt = g_gameState.frameTime.character.time;
#else
            float dt = g_gameState.frameTime.play.time;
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

void SaveMessageState::DrawMessage() {
#if defined(VERSION_GUPE8P)
    float dt = (g_gameState.frameTime.character.time <= 1.0f / 60.0f)
                   ? (1.0f / 60.0f)
                   : g_gameState.frameTime.character.time;
#else
    float dt = (g_gameState.frameTime.play.time <= 1.0f / 60.0f) ? (1.0f / 60.0f)
                                                                 : g_gameState.frameTime.play.time;
#endif
    m_time += dt;
    if (m_fade < 1.0f || m_currentId < 0) {
        return;
    }
    m_minTime -= dt;

    boost::shared_ptr<TMessageDisp> message = m_message.lock();
    if (message) {
        Rt2dBrush *brush = message->m_brush;
        const SaveMessageEntry *entry = &s_entries[m_currentId];
        Rt2dBrushSetRGBA(brush, &s_textColor, &s_textColor, &s_textColor, &s_textColor);
        message->m_alignment = TMessageDisp::ALIGN_CENTER;
        message->m_fontHeight = 0.05f;
        message->DrawMessage(entry->textId, 1, 0, s_basePos[0] + s_textOffset[0],
                             s_basePos[1] + s_textOffset[1], NULL, 0);

        if (entry->optionCount > 0 && entry->optionTextIds[0] >= 0) {
            /* Preconditions: every shipped entry in s_entries with options has optionLayout 1 or
             * 2, and IsPal50Hz() returns 0 outside PAL, so x, dx, y and dy are always assigned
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
                if (IsPal50Hz() == 0) {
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
                message->DrawMessage(entry->optionTextIds[i], 1, 0, x, y, NULL, 0);
                x += dx;
                y += dy;
            }
            Rt2dBrushSetRGBA(brush, &s_textColor, &s_textColor, &s_textColor, &s_textColor);
        }
    }
}

void SaveMessageState::DrawWindow() const {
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
    Display2DSquare(&backdropRect, &s_backdropColor, NULL);

    width *= 2;
    RwRect boxRect = {
        left + 5,
        top + 5,
        width - 10,
        height - 10,
    };
    Display2DSquare(&boxRect, &s_boxColor, NULL);

    RwRect borderRects[4] = {
        {left, top, 4, height},
        {left + width - 4, top, 4, height},
        {left + 4, top, width - 8, 4},
        {left + 4, top + (height - 4), width - 8, 4},
    };
    Display2DSquare(&borderRects[0], &s_borderColor, NULL);
    Display2DSquare(&borderRects[1], &s_borderColor, NULL);
    Display2DSquare(&borderRects[2], &s_borderColor, NULL);
    Display2DSquare(&borderRects[3], &s_borderColor, NULL);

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
 * HideImmediate; no release has a copy. HideImmediate loads the pointer to the state once, while
 * its neighbours load it for every member (the PS2 release (SLUS-21261, 0x60B050) and the North
 * American Xbox release (0x2A5BC0) do the same), and 0.0f is the first constant of the file (USA
 * (GUPE8P) 0x805F9168), so the file's last function used it. With these statements in HideImmediate
 * it stands behind the 0.2f of DrawMessage. Revisit if a build that keeps the function turns up. */
void SaveMessageState::Reset() {
    m_requestedId = -1;
    m_currentId = -2;
    m_isClosing = 1;
    m_fade = 0.0f;
    m_closeDelay = 0;
}
