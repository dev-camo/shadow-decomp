/* PJSCamera::StageCameraManager (class name from RTTI) and its implementation object. File name
 * inferred from the class. The implementation class, method, member and local names are inferred.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 * Addresses in comments are USA (GUPE8P) ones. */
#include "Game/StageCameraManager.h"
#include "Game/AngleConversion.h"
#include "Game/CameraMode.h"
#include "Game/CameraRequest.h"
#include "Game/CharInfo.h"
#include "Game/PJSCameraSystem.h"
#include "Game/PJSCameraIds.h"
#include "Game/PJSCameraTargetInfo.h"
#include "Game/Player.h"
#include "Game/SetCameraDataManager.h"
#include "Game/SharedConstants.h"
#include "Game/StageCameraPostProcess.h"
#include "Game/BitSet.h"
#include "Game/StageCameraSystem.h"
#include "Game/GameState.h"
#include "Game/NearZero.h"
#include "Game/CameraManager.h"
#include "Game/StageActionManager.h"
#include "Game/SetCameraData.h"
#include "Game/SetCameraTrigger.h"
#include "Game/StageBaseCamera.h"
#include "Game/StageDefaultCamera.h"
#include "Game/StageUtilityCamera.h"
#include "Game/PlayerManager.h"
#include "boost/weak_ptr.hpp"
#include <list>
#include <vector>

using PJSCamera::ExternalCameraRequest;
using PJSCamera::StageCameraManager;
using PJSCamera::StageCameraPostProcess;
using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraRequest;
using SonicteamUSA::System::Camera::CreateCameraMode;
using SonicteamUSA::System::Camera::CreateCameraRequest;
using SonicteamUSA::System::Camera::g_defaultRoll;
using SonicteamUSA::System::Camera::g_defaultViewAngles;
using SonicteamUSA::System::Camera::ReleaseCameraRequest;

/* The implementation of PJSCamera::StageCameraManager (placeholder name after its constructor; the
 * original class is unknown). m_state selects the camera, and SetState builds the camera mode entry
 * of the new state in m_entry. m_slot holds a second camera mode (PJSCamera::Mode::General) that is
 * activated while the active camera's mode is of another kind (the kinds are compared through
 * GetId) and released after a timeout. */
class UnkStageCameraImpl_801CBB30 {
  public:
    /* Which camera is active (type and value names inferred). An enumeration: the PS2 release
     * (SLUS-21261) keeps m_state in one byte (its SetState reads it at 0x42F840 and stores it at
     * 0x42FECC), the size of a small enumeration there. */
    enum State {
        /* None of the others. */
        STATE_DEFAULT = 0,
        /* The camera sources: the default source, a set-data entry or the external source (see
         * UnkCameraSources_801C9200). */
        STATE_SOURCE = 1,
        /* The trigger in m_currentTrigger. */
        STATE_TRIGGER = 2,
        /* The external camera request in front of m_requests. */
        STATE_EXTERNAL = 3,
        /* The camera that is used while StageAction::DeadAction runs. */
        STATE_DEAD = 4
    };

    /* 0x801CBB30. */
    explicit UnkStageCameraImpl_801CBB30(int index);
    /* 0x801CB8E8: releases everything with Clear and removes the owner from fn_80099954's
     * manager. */
    ~UnkStageCameraImpl_801CBB30();

    /* 0x801C98D8: releases m_entry, clears m_currentTrigger and m_state, deletes the triggers and
     * empties the vectors and m_requests. */
    void Clear();
    /* 0x801C9B00: empties m_requests and rebuilds the triggers: for each entry of the stage's
     * SetCameraDataManager (the one in fn_80099954's manager) whose m_setFlag has
     * SET_CAMERA_BIT_HARD_SET set when g_gameState.sequence.isHardMode is set, otherwise
     * SET_CAMERA_BIT_NORMAL_SET, it creates a trigger and keeps it in m_modeTriggers when the
     * entry's m_mode is not 0, otherwise in m_noModeTriggers. The vectors are emptied without
     * deleting the triggers they held; the constructor is the only caller. Unchecked preconditions:
     * fn_80099954's manager must hold a SetCameraDataManager (its pointer is loaded at 0x801C9B20
     * and passed to GetDataCount without a check at 0x801C9B28). Every entry pointer in it must be
     * valid: each entry's m_setFlag is passed to Test at 0x801C9B94 and 0x801C9BF4, and the m_mode
     * of each selected entry is read at 0x801C9BA4. Each trigger allocation must succeed: a failed
     * allocation only skips the constructor (the null test is at 0x801C9C08), and the null pointer
     * is then dereferenced at 0x801C9C20. Each trigger keeps its entry's pointer (the trigger
     * constructor at 0x801C8AD0 stores it and reads the entry's shape through it) and later reads
     * the entry through it (FindNoModeTrigger at 0x801C9D74, FindModeTrigger at 0x801C9E2C), so the
     * selected entries must stay alive until Clear, which the implementation's destructor calls
     * (0x801CB904), deletes the triggers. */
    void BuildTriggers();
    /* 0x801C9D38: the first trigger of m_noModeTriggers whose entry's m_command equals command and
     * whose probe the character touches (CheckHit); the search stops at the first entry whose word
     * is greater than id, so the triggers are assumed to be sorted by that word. Null when there is
     * none. */
    UnkCameraTrigger_801C8AD0 *FindNoModeTrigger(boost::shared_ptr<CharInfo> charInfo, int command,
                                                 bool useSegment);
    /* 0x801C9DF0: the first trigger of m_modeTriggers whose entry's m_level is at least
     * minLevel and whose probe the character touches; the search stops at the first entry below
     * minLevel, so the triggers are assumed to be sorted by that word in descending order. Null
     * when there is none. */
    UnkCameraTrigger_801C8AD0 *FindModeTrigger(boost::shared_ptr<CharInfo> charInfo, int minLevel,
                                               bool useSegment);
    /* 0x801C9EA4: releases m_entry, builds the camera mode entry of the new state and updates
     * m_slot. trigger is the new trigger for STATE_TRIGGER and the set-data entry's trigger for
     * STATE_SOURCE (may be null there); request is the external request that is being removed (may
     * be null).
     * Unchecked preconditions: m_postProcess must not be null when the old state is STATE_DEFAULT
     * (stored through at 0x801C9F14), when it is STATE_EXTERNAL with a request whose bit 2 is set
     * (0x801C9F04), and for the new state STATE_DEFAULT (passed to ResetTransparency at 0x801CA1AC)
     * or STATE_EXTERNAL with a front request whose bit 2 is set (0x801CA13C). m_requests must not
     * be empty for STATE_EXTERNAL and for STATE_DEAD from STATE_EXTERNAL (front is called without a
     * check at 0x801CA110, 0x801C9F54 and, while m_slot is active, 0x801CA584); for STATE_DEAD from
     * STATE_EXTERNAL, the front request must not be empty (read at 0x801C9F68). For STATE_DEAD
     * otherwise, m_target must not be null (passed to the CameraModeParam constructor at
     * 0x801CA03C; its bit set is tested at 0x801CA04C). For STATE_TRIGGER, trigger must not be null
     * (read at 0x801CA360). While m_slot is active, the camera modes compared through GetId must be
     * live: m_slot's (read at 0x801CA5C8, 0x801CA6B0, 0x801CA758 and 0x801CA800), m_entry's in
     * STATE_EXTERNAL (0x801CA5E0) and, in STATE_SOURCE, the selected source's unless it is the
     * set-data source or the external source with bit 0 of the sources' field_0x38 set
     * (0x801CA818). */
    void SetState(State state, UnkCameraTrigger_801C8AD0 *trigger, ExternalCameraRequest *request);
    /* 0x801CA918: looks for a trigger of at least minLevel (FindModeTrigger). When there is one and
     * it is not the current trigger, enters STATE_SOURCE when its entry's m_level is -1, otherwise
     * STATE_TRIGGER, with request. Returns whether a trigger was found. */
    bool TryTriggers(boost::shared_ptr<CharInfo> charInfo, int minLevel, bool useSegment,
                     ExternalCameraRequest *request);
    /* 0x801CA9D8: while m_slot is active, advances m_timer by dt until it passes 2. When m_slot
     * holds an entry and no state change happened in this frame (bit 0 of m_flags), releases the
     * slot once m_timer is past 2, the character moves (the squared length of charInfo's velocity
     * is at least 0.0001) and the directions of the slot's camera mode and of m_entry's camera mode
     * are within 20 degrees of each other with their x and then their y component cleared;
     * m_entry's adjuster is then replaced (ChangeAdjust). Otherwise releases the slot when bit 5 of
     * m_flags is set. Releasing clears m_timer and sets bit 0 of m_flags. Unchecked preconditions:
     * on the movement test, charInfo must not be empty (its pointer is read at 0x801CAA5C); on the
     * direction test, m_slot's camera mode must be live (its direction is read at 0x801CAA90), as
     * must m_entry (passed to its GetMode at 0x801CAAA8) and m_entry's camera mode (its direction
     * is read at 0x801CAAB4). */
    void UpdateSlotTimer(boost::shared_ptr<CharInfo> charInfo, float dt);
    /* Deactivates m_slot, clears m_timer and marks the state change of this frame (name inferred).
     * UpdateSlotTimer holds two expanded copies (0x801CAB74 and 0x801CABB4). The North American
     * Xbox release has the function at 0x160D10 and calls it for the first of them (0x160F9D). It
     * is defined outside the class because the compiler compiled it before UpdateSlotTimer: 0.0f
     * stands before that function's 2.0f in the literal pool (0x805F5CE0 and 0x805F5CE4), and none
     * of the linked functions there uses it. */
    void ReleaseSlot();
    /* 0x801CABEC: when bit 1 of m_flags is set: while m_slot is not active, compares the kind of
     * the slot's camera mode with the camera of the current state and marks the slot active when
     * they are of the same kind, otherwise activates it and sets bit 0 of m_flags (a trigger or
     * set-data entry with SET_CAMERA_BIT_NO_UTILITY ends the update). Then, while m_slot is active,
     * passes bits 2 and 3 of m_flags as the two input flags to OnInput of the slot's camera mode
     * when it holds an entry, otherwise of m_entry's, and clears m_timer. Unchecked preconditions:
     * m_slot's camera mode must be live wherever it is compared or called (read at 0x801CAC70,
     * 0x801CACE0, 0x801CAD60, 0x801CAE00 and 0x801CAECC); in STATE_SOURCE the selected source's
     * camera mode must be live (0x801CAD78); in STATE_EXTERNAL, m_requests must not be empty (front
     * is called without a check at 0x801CADC4) and, for a request with bit 0 set, m_entry and its
     * camera mode must be live (passed to GetMode at 0x801CADF4, read at 0x801CAE18); while m_slot
     * is active without an entry, the same holds for m_entry (0x801CAEE8) and its camera mode
     * (0x801CAEF4). */
    void UpdateSlot();
    /* 0x801CAF2C: passes mode to the camera sources' ClearExternal; when it cleared the external
     * source in STATE_SOURCE, enters that state again to rebuild the camera. */
    void ClearExternal(boost::shared_ptr<CameraMode> mode);
    /* 0x801CAFA0: passes mode and the values to the camera sources' SetExternal and, in
     * STATE_SOURCE, enters that state again to rebuild the camera. */
    void SetExternal(boost::shared_ptr<CameraMode> mode, int arg1, const CameraAdjustParam *params,
                     u32 flags, int arg4);
    /* 0x801CB028, STATE_TRIGGER: while the character is in the current trigger (always for
     * RANGE_PLANE), looks for a trigger of a higher level; otherwise looks for any trigger and
     * enters STATE_SOURCE when there is none. Then updates the slot and its timer. m_currentTrigger
     * must not be null (read at 0x801CB04C). */
    void UpdateTriggerState(boost::shared_ptr<CharInfo> charInfo, float dt);
    /* 0x801CB174, STATE_SOURCE: with the set-data source selected, looks for a trigger of a higher
     * level while the character is in the current trigger (if any), otherwise for any trigger, and
     * when none is found, a no-mode trigger with command 1 clears the set-data source and enters
     * STATE_SOURCE again. With another source, looks for any trigger. Then updates the slot and its
     * timer. */
    void UpdateSourceState(boost::shared_ptr<CharInfo> charInfo, float dt);
    /* 0x801CB330, STATE_EXTERNAL: updates the slot and its timer. */
    void UpdateExternalState(boost::shared_ptr<CharInfo> charInfo, float dt);
    /* 0x801CB394, STATE_DEFAULT: looks for a trigger and enters STATE_SOURCE when there is none.
     * dt is not used. */
    void UpdateDefaultState(boost::shared_ptr<CharInfo> charInfo, float dt);
    /* 0x801CB408: while the running stage action is StageAction::Dead (DeadAction), enters
     * STATE_DEAD (setting bit 4 of m_flags) unless it is in that state already. Otherwise sets bits
     * 1 and 3 of m_flags while bit 0x3C of the target's bit set is set, bits 1 and 2 while the
     * target's floats at 0x4C and 0x50 are not both near 0, and, outside STATE_DEAD, bit 5 when
     * neither holds any more and m_slot was not active when the bit-0x3C phase began. m_target must
     * not be null (loaded at 0x801CB45C; its bit set is tested at 0x801CB468). */
    void UpdateFlags();
    /* 0x801CB580: removes request from m_requests. When none is left, tries the triggers for the
     * character and enters STATE_SOURCE when there is none, or STATE_DEFAULT when the character
     * info is gone; otherwise enters STATE_EXTERNAL for the next request. */
    void RemoveRequest(boost::shared_ptr<ExternalCameraRequest> request);
    /* 0x801CB804: adds request in front of m_requests and enters STATE_EXTERNAL. */
    void AddRequest(boost::shared_ptr<ExternalCameraRequest> request);
    /* 0x801CB894: unless the state is STATE_EXTERNAL, stops the shake of camera unit 0 and enters
     * STATE_DEFAULT. */
    void fn_801CB894();
    /* Clears m_flags, the flags of one update (name inferred).
     * Matching workaround: an inline member inferred from the call site. The original calls
     * scoped_ptr's operator-> out of line for this statement only (USA 0x801C966C, copy at
     * 0x801C969C) and then BitSet32::Clear on m_flags; the other m_impl-> calls in
     * StageCameraManager::Update expand the operator. This compiler keeps the operator out of line
     * only for the object argument of an inline call that is the whole statement; written as
     * m_impl->m_flags.Clear() the operator is expanded. Revisit when the original member is
     * known. */
    void ClearFrameFlags() {
        m_flags.Clear();
    }

    /* The index of the player and camera. */
    /* 0x00 */ int m_index;
    /* 0x04 */ StageCameraManager *m_owner;
    /* The target information of the camera unit m_index. */
    /* 0x08 */ PJSCamera::PJSCameraTargetInfo *m_target;
    /* 0x0C */ StageCameraPostProcess *m_postProcess;
    /* The camera mode of the default camera source. */
    /* 0x10 */ UnkModeHolder_801CF3C0 m_defaultMode;
    /* 0x18 */ UnkCameraSources_801C9200 m_sources;
    /* 0x54 */ UnkCamModeSlot_801CF664 m_slot;
    /* 0x68 */ float m_timer;
    /* 0x6C */ State m_state;
    /* Cleared at the end of every update. Bit 0: the state changed or the slot was released; bit
     * 1: UpdateSlot has work; bits 2 and 3: passed to OnInput; bit 4: STATE_DEAD entered; bit 5:
     * release the slot. */
    /* 0x70 */ BitSet32 m_flags;
    /* Bit 0: the phase of the player's status bit ParallelMove is running; bit 1: m_slot was active
     * when it began. */
    /* 0x74 */ BitSet32 m_flags2;
    /* 0x78 */ UnkCameraTrigger_801C8AD0 *m_currentTrigger;
    /* 0x7C */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraRequest> m_entry;
    /* 0x84 */ std::list<boost::shared_ptr<ExternalCameraRequest> > m_requests;
    /* The triggers of the entries with a camera mode (m_mode not 0). */
    /* 0x90 */ std::vector<UnkCameraTrigger_801C8AD0 *> m_modeTriggers;
    /* The triggers of the entries without a camera mode. */
    /* 0x9C */ std::vector<UnkCameraTrigger_801C8AD0 *> m_noModeTriggers;

  private:
    /* Reconstruction safeguards: the native copy and assignment are not recovered. */
    UnkStageCameraImpl_801CBB30(const UnkStageCameraImpl_801CBB30 &);
    UnkStageCameraImpl_801CBB30 &operator=(const UnkStageCameraImpl_801CBB30 &);
};
CHECK_OFFSETOF(UnkStageCameraImpl_801CBB30, m_sources, 0x18);
CHECK_OFFSETOF(UnkStageCameraImpl_801CBB30, m_slot, 0x54);
CHECK_OFFSETOF(UnkStageCameraImpl_801CBB30, m_timer, 0x68);
CHECK_OFFSETOF(UnkStageCameraImpl_801CBB30, m_entry, 0x7C);
CHECK_OFFSETOF(UnkStageCameraImpl_801CBB30, m_requests, 0x84);
CHECK_OFFSETOF(UnkStageCameraImpl_801CBB30, m_modeTriggers, 0x90);
CHECK_SIZEOF(UnkStageCameraImpl_801CBB30, 0xA8);

const char *StageCameraManager::s_name = "StageCameraManager";

UnkStageCameraImpl_801CBB30::UnkStageCameraImpl_801CBB30(int index)
    : m_index(index), m_owner(0), m_target(0), m_postProcess(0), m_defaultMode(index), m_sources(),
      m_slot(index), m_timer(0.0f), m_state(STATE_DEFAULT), m_flags(0), m_flags2(0),
      m_currentTrigger(0), m_entry(), m_requests(), m_modeTriggers(), m_noModeTriggers() {}

UnkStageCameraImpl_801CBB30::~UnkStageCameraImpl_801CBB30() {
    Clear();
    UnkFollowerManagerSingleton_80099954::Instance()->RemoveStageCameraManager(m_owner);
}

void UnkStageCameraImpl_801CBB30::fn_801CB894() {
    if (m_state != STATE_EXTERNAL) {
        CameraManager::Instance()->StopShake(0);
        SetState(STATE_DEFAULT, 0, 0);
    }
}

void UnkStageCameraImpl_801CBB30::AddRequest(boost::shared_ptr<ExternalCameraRequest> request) {
    m_requests.push_front(request);
    SetState(STATE_EXTERNAL, 0, 0);
}

void UnkStageCameraImpl_801CBB30::RemoveRequest(boost::shared_ptr<ExternalCameraRequest> request) {
    m_requests.remove(request);
    if (m_requests.empty()) {
        boost::shared_ptr<CharInfo> charInfo =
            PlayerManager::Instance()->GetPlayerByUser(m_index).lock();
        if (charInfo) {
            if (!TryTriggers(charInfo, -1, false, request.get())) {
                SetState(STATE_SOURCE, 0, request.get());
            }
        } else {
            SetState(STATE_DEFAULT, 0, request.get());
        }
    } else {
        SetState(STATE_EXTERNAL, 0, request.get());
    }
}

void UnkStageCameraImpl_801CBB30::UpdateFlags() {
    if (StageActionManager::Instance()->m_actionId == StageAction::Dead) {
        if (m_state != STATE_DEAD) {
            m_flags.Set(4);
            SetState(STATE_DEAD, 0, 0);
        }
    } else if (m_target->m_playerStatus.Test(Player::PlayerStatus::ParallelMove)) {
        m_flags.Set(1);
        m_flags.Set(3);
        if (!m_flags2.Test(0)) {
            if (m_slot.m_active) {
                m_flags2.Set(1);
            }
            m_flags2.Set(0);
        }
    } else if (!(m_target->m_subStick.x * m_target->m_subStick.x +
                     m_target->m_subStick.y * m_target->m_subStick.y <
                 0.0001f)) {
        m_flags.Set(1);
        m_flags.Set(2);
        m_flags2.Reset(0);
    } else if (m_flags2.Test(0)) {
        if (!m_flags2.Test(1) && m_state != STATE_DEAD) {
            m_flags.Set(5);
        }
        m_flags2.Reset(0);
        m_flags2.Reset(1);
    }
}

void UnkStageCameraImpl_801CBB30::UpdateDefaultState(boost::shared_ptr<CharInfo> charInfo,
                                                     float dt) {
    if (!TryTriggers(charInfo, -1, false, 0)) {
        SetState(STATE_SOURCE, 0, 0);
    }
}

void UnkStageCameraImpl_801CBB30::UpdateExternalState(boost::shared_ptr<CharInfo> charInfo,
                                                      float dt) {
    UpdateSlot();
    UpdateSlotTimer(charInfo, dt);
}

void UnkStageCameraImpl_801CBB30::UpdateSourceState(boost::shared_ptr<CharInfo> charInfo,
                                                    float dt) {
    if (m_sources.m_state == 1) {
        bool inside = false;
        if (m_currentTrigger != 0) {
            inside = m_currentTrigger->CheckHit(charInfo, m_target, false);
        }
        if (inside) {
            TryTriggers(charInfo, m_currentTrigger->m_data->m_level + 1, true, 0);
        } else if (!TryTriggers(charInfo, -1, true, 0)) {
            if (FindNoModeTrigger(charInfo, 1, true)) {
                m_sources.ClearData();
                SetState(STATE_SOURCE, 0, 0);
            }
        }
    } else {
        TryTriggers(charInfo, -1, true, 0);
    }
    UpdateSlot();
    UpdateSlotTimer(charInfo, dt);
}

void UnkStageCameraImpl_801CBB30::UpdateTriggerState(boost::shared_ptr<CharInfo> charInfo,
                                                     float dt) {
    bool inside;
    if (m_currentTrigger->m_data->m_shape.m_range != UnkCameraShape_801C886C::RANGE_PLANE) {
        inside = m_currentTrigger->CheckHit(charInfo, m_target, false);
    } else {
        inside = true;
    }
    if (inside) {
        TryTriggers(charInfo, m_currentTrigger->m_data->m_level + 1, true, 0);
    } else if (!TryTriggers(charInfo, -1, true, 0)) {
        SetState(STATE_SOURCE, 0, 0);
    }
    UpdateSlot();
    UpdateSlotTimer(charInfo, dt);
}

void UnkStageCameraImpl_801CBB30::SetExternal(boost::shared_ptr<CameraMode> mode, int arg1,
                                              const CameraAdjustParam *params, u32 flags,
                                              int arg4) {
    m_sources.SetExternal(mode, arg1, params, flags, arg4);
    if (m_state == STATE_SOURCE) {
        SetState(STATE_SOURCE, 0, 0);
    }
}

void UnkStageCameraImpl_801CBB30::ClearExternal(boost::shared_ptr<CameraMode> mode) {
    if (m_sources.ClearExternal(mode) && m_state == STATE_SOURCE) {
        SetState(STATE_SOURCE, 0, 0);
    }
}

void UnkStageCameraImpl_801CBB30::UpdateSlot() {
    if (!m_flags.Test(1)) {
        return;
    }
    if (!m_slot.m_active) {
        switch (m_state) {
        case STATE_TRIGGER:
            if (m_currentTrigger != 0) {
                if (m_currentTrigger->m_data->m_setFlag.Test(SET_CAMERA_BIT_NO_UTILITY)) {
                    return;
                }
                if (m_currentTrigger->m_data->m_mode == m_slot.m_mode->GetId()) {
                    m_slot.m_active = true;
                } else {
                    m_slot.Activate();
                    m_flags.Set(0);
                }
            }
            break;
        case STATE_SOURCE:
            /* Original behaviour: with the set-data source selected, the comparison of the
             * set-data entry's m_mode is followed by the comparison of the selected source's
             * camera mode, so both run (the branch at 0x801CAD04 goes on to the external-source
             * test at 0x801CAD1C instead of leaving the switch). */
            if (m_sources.m_state == 1) {
                const UnkSetCameraData_801C7D58 *data = m_sources.GetData();
                if (data->m_setFlag.Test(SET_CAMERA_BIT_NO_UTILITY)) {
                    return;
                }
                if (data->m_mode == m_slot.m_mode->GetId()) {
                    m_slot.m_active = true;
                } else {
                    m_slot.Activate();
                    m_flags.Set(0);
                }
            }
            if (m_sources.m_state == 2 && (m_sources.field_0x38 & 1)) {
                return;
            }
            {
                boost::shared_ptr<CameraMode> mode = m_sources.GetMode();
                if (mode->GetId() == m_slot.m_mode->GetId()) {
                    m_slot.m_active = true;
                } else {
                    m_slot.Activate();
                    m_flags.Set(0);
                }
            }
            break;
        case STATE_EXTERNAL: {
            boost::shared_ptr<ExternalCameraRequest> request = m_requests.front();
            if (request && (request->field_0x8 & 1)) {
                if (m_entry->GetMode()->GetId() == m_slot.m_mode->GetId()) {
                    m_slot.m_active = true;
                } else {
                    m_slot.Activate();
                    m_flags.Set(0);
                }
            }
            break;
        }
        }
    }
    if (m_slot.m_active) {
        int flags = 0;
        if (m_flags.Test(2)) {
            flags |= CameraMode::INPUT_FLAG_SUB_STICK;
        }
        if (m_flags.Test(3)) {
            flags |= CameraMode::INPUT_FLAG_PARALLEL_MOVE;
        }
        if (m_slot.HasEntry()) {
            m_slot.m_mode->OnInput(flags);
        } else {
            m_entry->GetMode()->OnInput(flags);
        }
        m_timer = 0.0f;
    }
}

void UnkStageCameraImpl_801CBB30::UpdateSlotTimer(boost::shared_ptr<CharInfo> charInfo, float dt) {
    if (m_slot.m_active && m_timer <= 2.0f) {
        m_timer += dt;
    }
    if (m_slot.HasEntry() && !m_flags.Test(0)) {
        if (m_timer > 2.0f) {
            if (!IsNearZero(charInfo->m_velocity)) {
                Vector3 slotDirection = m_slot.m_mode->m_view.GetDirection();
                Vector3 entryDirection = m_entry->GetMode()->m_view.GetDirection();
                Vector3 a;
                Vector3 b;

                a = slotDirection;
                b = entryDirection;
                a.x = 0.0f;
                b.x = 0.0f;
                float angleX = AngleBetween(&a, &b);

                a = slotDirection;
                b = entryDirection;
                a.y = 0.0f;
                b.y = 0.0f;
                float angleY = AngleBetween(&a, &b);

                float limit = DegreesToRadians(20.0f);
                if (angleX < limit && angleY < limit) {
                    CameraAdjustParam params(2.0f);
                    m_entry->ChangeAdjust(PJSCamera::Adjust::LinerLocal, &params);
                    ReleaseSlot();
                    return;
                }
            }
        }
        if (m_flags.Test(5)) {
            ReleaseSlot();
        }
    }
}

void UnkStageCameraImpl_801CBB30::ReleaseSlot() {
    m_slot.Deactivate();
    m_timer = 0.0f;
    m_flags.Set(0);
}

bool UnkStageCameraImpl_801CBB30::TryTriggers(boost::shared_ptr<CharInfo> charInfo, int minLevel,
                                              bool useSegment, ExternalCameraRequest *request) {
    UnkCameraTrigger_801C8AD0 *trigger = FindModeTrigger(charInfo, minLevel, useSegment);
    if (trigger != 0) {
        if (trigger != m_currentTrigger) {
            if (trigger->m_data->m_level == -1) {
                SetState(STATE_SOURCE, trigger, request);
            } else {
                SetState(STATE_TRIGGER, trigger, request);
            }
        }
        return true;
    }
    return false;
}

void UnkStageCameraImpl_801CBB30::SetState(State state, UnkCameraTrigger_801C8AD0 *trigger,
                                           ExternalCameraRequest *request) {
    ReleaseCameraRequest(m_entry);

    switch (m_state) {
    case STATE_EXTERNAL:
        if (request != 0 && (request->field_0x8 & 4)) {
            m_postProcess->m_enabled = true;
        }
        break;
    case STATE_DEFAULT:
        m_postProcess->m_enabled = true;
        break;
    }

    switch (state) {
    case STATE_DEAD:
        if (m_state == STATE_EXTERNAL) {
            boost::shared_ptr<ExternalCameraRequest> front = m_requests.front();
            if (front->field_0x8 & 8) {
                boost::shared_ptr<CameraMode> mode =
                    CreateCameraMode(g_unk805F5D18, &lbl_805812E4, m_index);
                m_entry = CreateCameraRequest(mode, 0x15, PJSCamera::Adjust::None, 0,
                                              CameraRequest::FLAG_RESET_START);
                break;
            }
        }
        {
            CameraModeParam modeParams(CameraManager::Instance()->GetEye(m_index),
                                       m_target->m_cameraTargetPos, g_defaultRoll,
                                       g_defaultViewAngles, 0);
            CameraAdjustParam params(
                m_target->m_playerStatus.Test(Player::PlayerStatus::OnGround) ? 1.0f : 0.2f);
            boost::shared_ptr<CameraMode> mode =
                CreateCameraMode(PJSCamera::Mode::FixEye, &modeParams, m_index);
            m_entry = CreateCameraRequest(mode, 0x15, PJSCamera::Adjust::LinerLocal, &params, 0);
        }
        break;
    case STATE_EXTERNAL: {
        boost::shared_ptr<ExternalCameraRequest> front = m_requests.front();
        if (front) {
            if (front->field_0x8 & 4) {
                m_postProcess->ResetTransparency();
            }
            m_entry = CreateCameraRequest(front->GetCameraMode(), 0x13, front->field_0xC,
                                          &front->field_0x10, 0);
        }
        break;
    }
    case STATE_DEFAULT:
        m_sources.Clear();
        m_postProcess->ResetTransparency();
        break;
    case STATE_SOURCE: {
        if (trigger != 0) {
            m_sources.SetData(trigger->m_data, m_index);
        }
        boost::shared_ptr<CameraMode> mode = m_sources.GetMode();
        u32 flags = m_sources.GetFlags() | CameraRequest::FLAG_KEEP_RUNNING;
        if (m_state == STATE_DEFAULT) {
            m_entry = CreateCameraRequest(mode, 1, PJSCamera::Adjust::None, 0,
                                          flags | CameraRequest::FLAG_RESET_START);
            break;
        }
        if (m_state == STATE_EXTERNAL && request != 0 &&
            request->field_0x3C != PJSCamera::Adjust::Void) {
            flags |= request->field_0x6C;
            m_entry =
                CreateCameraRequest(mode, 1, request->field_0x3C, &request->field_0x40, flags);
            break;
        }
        int arg2 = m_sources.fn_801C8D94();
        const CameraAdjustParam *params = m_sources.GetParams();
        m_entry = CreateCameraRequest(mode, 1, arg2, params, flags);
        break;
    }
    case STATE_TRIGGER: {
        boost::shared_ptr<CameraMode> mode =
            CreateCameraMode(trigger->m_data->m_mode, &trigger->m_data->m_modeParams, m_index);
        u32 flags = trigger->m_data->GetRequestFlags() | CameraRequest::FLAG_KEEP_RUNNING;
        if (m_state == STATE_DEFAULT) {
            m_entry =
                CreateCameraRequest(mode, trigger->m_data->m_level + 2, PJSCamera::Adjust::None, 0,
                                    flags | CameraRequest::FLAG_RESET_START);
            break;
        }
        if (m_state == STATE_EXTERNAL && request != 0 &&
            request->field_0x3C != PJSCamera::Adjust::Void) {
            flags |= request->field_0x6C;
            m_entry = CreateCameraRequest(mode, trigger->m_data->m_level + 2, request->field_0x3C,
                                          &request->field_0x40, flags);
            break;
        }
        m_entry =
            CreateCameraRequest(mode, trigger->m_data->m_level + 2, trigger->m_data->m_adjustId,
                                &trigger->m_data->m_cameraParams, flags);
        break;
    }
    }

    if (m_slot.m_active) {
        switch (state) {
        case STATE_DEFAULT:
            m_slot.Deactivate();
            break;
        case STATE_EXTERNAL: {
            boost::shared_ptr<ExternalCameraRequest> front = m_requests.front();
            if (front && m_entry) {
                if (front->field_0x8 & 2) {
                    if (m_entry->GetMode()->GetId() == m_slot.m_mode->GetId()) {
                        if (m_slot.HasEntry()) {
                            m_slot.Deactivate();
                            m_slot.m_active = true;
                        }
                    } else if (!m_slot.HasEntry()) {
                        m_slot.Activate();
                    }
                } else {
                    m_slot.Deactivate();
                }
            }
            break;
        }
        case STATE_TRIGGER:
            if (trigger != 0) {
                if (trigger->m_data->m_setFlag.Test(SET_CAMERA_BIT_NO_UTILITY) ||
                    trigger->m_data->m_setFlag.Test(SET_CAMERA_BIT_CANCEL_UTIL)) {
                    m_slot.Deactivate();
                } else if (trigger->m_data->m_mode == m_slot.m_mode->GetId()) {
                    if (m_slot.HasEntry()) {
                        m_slot.Deactivate();
                        m_slot.m_active = true;
                    }
                } else if (!m_slot.HasEntry()) {
                    m_slot.Activate();
                }
            }
            break;
        case STATE_SOURCE:
            if (m_sources.m_state == 1) {
                const UnkSetCameraData_801C7D58 *data = m_sources.GetData();
                if (data->m_setFlag.Test(SET_CAMERA_BIT_NO_UTILITY) ||
                    data->m_setFlag.Test(SET_CAMERA_BIT_CANCEL_UTIL)) {
                    m_slot.Deactivate();
                } else if (data->m_mode == m_slot.m_mode->GetId()) {
                    if (m_slot.HasEntry()) {
                        m_slot.Deactivate();
                        m_slot.m_active = true;
                    }
                } else if (!m_slot.HasEntry()) {
                    m_slot.Activate();
                }
            } else if (m_sources.m_state == 2 && (m_sources.field_0x38 & 1)) {
                m_slot.Deactivate();
            } else {
                boost::shared_ptr<CameraMode> mode = m_sources.GetMode();
                if (mode->GetId() == m_slot.m_mode->GetId()) {
                    if (m_slot.HasEntry()) {
                        m_slot.Deactivate();
                        m_slot.m_active = true;
                    }
                } else if (!m_slot.HasEntry()) {
                    m_slot.Activate();
                }
            }
            break;
        }
    }

    m_currentTrigger = trigger;
    m_state = state;
    m_flags.Set(0);
}

UnkCameraTrigger_801C8AD0 *
UnkStageCameraImpl_801CBB30::FindModeTrigger(boost::shared_ptr<CharInfo> charInfo, int minLevel,
                                             bool useSegment) {
    std::vector<UnkCameraTrigger_801C8AD0 *>::iterator it = m_modeTriggers.begin();
    UnkCameraTrigger_801C8AD0 *found = 0;
    for (; it != m_modeTriggers.end(); ++it) {
        UnkCameraTrigger_801C8AD0 *trigger = *it;
        if (trigger->m_data->m_level < minLevel) {
            break;
        }
        if (trigger->CheckHit(charInfo, m_target, useSegment)) {
            found = trigger;
            break;
        }
    }
    return found;
}

UnkCameraTrigger_801C8AD0 *
UnkStageCameraImpl_801CBB30::FindNoModeTrigger(boost::shared_ptr<CharInfo> charInfo, int command,
                                               bool useSegment) {
    std::vector<UnkCameraTrigger_801C8AD0 *>::iterator it = m_noModeTriggers.begin();
    UnkCameraTrigger_801C8AD0 *found = 0;
    for (; it != m_noModeTriggers.end(); ++it) {
        UnkCameraTrigger_801C8AD0 *trigger = *it;
        if (trigger->m_data->m_command < command) {
            continue;
        }
        if (trigger->m_data->m_command > command) {
            break;
        }
        if (trigger->CheckHit(charInfo, m_target, useSegment)) {
            found = trigger;
            break;
        }
    }
    return found;
}

void UnkStageCameraImpl_801CBB30::BuildTriggers() {
    m_requests.clear();
    SetCameraDataManager *setData = UnkFollowerManagerSingleton_80099954::Instance()->m_setData;
    int count = setData->GetDataCount();
    m_modeTriggers.clear();
    m_noModeTriggers.clear();
    if (count > 0) {
        /* SET_CAMERA_BIT_HARD_SET or SET_CAMERA_BIT_NORMAL_SET */
        int bit =
            g_gameState.sequence.isHardMode ? SET_CAMERA_BIT_HARD_SET : SET_CAMERA_BIT_NORMAL_SET;
        std::vector<UnkSetCameraData_801C7D58 *>::iterator it;
        std::vector<UnkSetCameraData_801C7D58 *>::iterator begin = setData->GetDataBegin();
        std::vector<UnkSetCameraData_801C7D58 *>::iterator end = setData->GetDataEnd();
        int modeCount = 0;
        int noModeCount = 0;

        for (it = begin; it != end; it++) {
            if ((*it)->m_setFlag.Test(bit)) {
                if ((*it)->m_mode == PJSCamera::Mode::Command) {
                    noModeCount++;
                } else {
                    modeCount++;
                }
            }
        }
        m_modeTriggers.reserve(modeCount);
        m_noModeTriggers.reserve(noModeCount);

        for (it = begin; it != end; it++) {
            if ((*it)->m_setFlag.Test(bit)) {
                UnkCameraTrigger_801C8AD0 *trigger = new UnkCameraTrigger_801C8AD0(*it);
                if (trigger->m_data->m_mode == PJSCamera::Mode::Command) {
                    m_noModeTriggers.push_back(trigger);
                } else {
                    m_modeTriggers.push_back(trigger);
                }
            }
        }
    }
}

void UnkStageCameraImpl_801CBB30::Clear() {
    ReleaseCameraRequest(m_entry);
    m_currentTrigger = 0;
    m_state = STATE_DEFAULT;
    for (std::vector<UnkCameraTrigger_801C8AD0 *>::iterator it = m_modeTriggers.begin();
         it != m_modeTriggers.end(); ++it) {
        delete *it;
    }
    m_modeTriggers.clear();
    for (std::vector<UnkCameraTrigger_801C8AD0 *>::iterator it = m_noModeTriggers.begin();
         it != m_noModeTriggers.end(); ++it) {
        delete *it;
    }
    m_noModeTriggers.clear();
    m_requests.clear();
}

StageCameraManager::StageCameraManager(Task *parent, int index)
    : Task(parent), m_impl(new UnkStageCameraImpl_801CBB30(index)), field_0x2C(0) {
    m_name = s_name;
    m_impl->m_owner = this;
    m_impl->m_postProcess =
        new StageCameraPostProcess(UnkTaskGroup_801D0A78::Instance()->field_0x4, this);
    m_impl->m_postProcess->ResetTransparency();
    m_impl->m_target =
        static_cast<PJSCameraTargetInfo *>(CameraManager::Instance()->GetTargetInfo(index));
    m_impl->BuildTriggers();
    m_impl->m_sources.SetDefault(m_impl->m_defaultMode.GetMode(), g_unk805E87D8, &lbl_8058135C, 0);
}

StageCameraManager::~StageCameraManager() {
    if (field_0x2C != 0) {
        delete field_0x2C;
        field_0x2C = 0;
    }
}

void StageCameraManager::Update(float dt) {
    boost::shared_ptr<CharInfo> charInfo =
        PlayerManager::Instance()->GetPlayerByUser(m_impl->m_index).lock();
    if (!charInfo) {
        return;
    }
    m_impl->UpdateFlags();
    switch (m_impl->m_state) {
    case UnkStageCameraImpl_801CBB30::STATE_DEFAULT:
        m_impl->UpdateDefaultState(charInfo, dt);
        break;
    case UnkStageCameraImpl_801CBB30::STATE_SOURCE:
        m_impl->UpdateSourceState(charInfo, dt);
        break;
    case UnkStageCameraImpl_801CBB30::STATE_TRIGGER:
        m_impl->UpdateTriggerState(charInfo, dt);
        break;
    case UnkStageCameraImpl_801CBB30::STATE_EXTERNAL:
        m_impl->UpdateExternalState(charInfo, dt);
        break;
    }
    m_impl->ClearFrameFlags();
}

void StageCameraManager::fn_801C94E0() {
    m_impl->fn_801CB894();
}

int StageCameraManager::GetIndex() {
    return m_impl->m_index;
}

void StageCameraManager::AddRequest(boost::shared_ptr<ExternalCameraRequest> request) {
    m_impl->AddRequest(request);
}

void StageCameraManager::RemoveRequest(boost::shared_ptr<ExternalCameraRequest> request) {
    m_impl->RemoveRequest(request);
}

void StageCameraManager::SetExternal(boost::shared_ptr<CameraMode> mode, int arg1,
                                     const CameraAdjustParam *params, u32 flags, int arg4) {
    m_impl->SetExternal(mode, arg1, params, flags, arg4);
}

void StageCameraManager::ClearExternal(boost::shared_ptr<CameraMode> mode) {
    m_impl->ClearExternal(mode);
}
