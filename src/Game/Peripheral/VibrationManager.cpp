#include "Game/Peripheral/Vibration.h"
#include "Game/GameState/GameState.h"
#include "Game/Peripheral/GamePeripheral.h"
#include "Game/Stage/StageInfoTable.h"
#include "Game/Common/TaskManager.h"

namespace Vibration {

const int kMaxUnits = 2;

ManagerTask::ManagerTask(Task *parent) : Task(parent) {
    m_name = "VibrationManager";
    SetUpdateWhilePaused();
}

ManagerTask::~ManagerTask() {}

void ManagerTask::Update(float dt) {
    Vibration::Manager::Instance()->Update(dt);
}

Manager::Manager() : m_state(STATE_STOPPED), m_activeCount(1), m_task(NULL) {
    m_task = new ManagerTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::PostSystem));
    m_units.reserve(kMaxUnits);
    for (int pad = 0; pad < kMaxUnits; pad++) {
        m_units.push_back(boost::shared_ptr<ManagerUnit>(new ManagerUnit(pad)));
    }
}

Manager::~Manager() {
    m_units.clear();
    if (m_task) {
        delete m_task;
    }
    m_task = NULL;
}

void Manager::Init() {
    for (UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
        (*it)->Init();
    }
}

void Manager::Start() {
    StopAll();
    if (StageInfoTable::Instance()->FindRecord(-1)->flags & StageInfo::FLAG_TWO_PLAYER) {
        m_activeCount = 2;
    } else {
        m_activeCount = 1;
    }
    for (int i = 0; i < m_activeCount; i++) {
        GetUnit(GamePeripheralSingleton::Instance()->m_userPads[i])->SetCharacter(i);
    }
    m_state = STATE_RUNNING;
}

void Manager::Reset() {
    for (UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
        (*it)->SetCharacter(-1);
    }
    StopAll();
    m_state = STATE_STOPPED;
    m_activeCount = 1;
}

void Manager::StopAll() {
    for (UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
        (*it)->Stop();
    }
}

void Manager::Update(float dt) {
    for (UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
        (*it)->Update(dt, m_state);
    }
}

int Manager::GetUnitIndex(int pad) {
    if (m_state == STATE_RUNNING) {
        GamePeripheral *peripheral = GamePeripheralSingleton::Instance();
        return peripheral->m_userPads[pad];
    }
    return pad;
}

boost::shared_ptr<ManagerUnit> &Manager::GetUnit(int index) {
    return m_units.at(index);
}

bool Manager::IsValidPad(int pad) {
    if (g_gameState.optionFlags.IsRumbleEnabled()) {
        if (pad == PAD_ALL) {
            return true;
        }
        if (pad >= 0 && pad < m_activeCount) {
            return true;
        }
    }
    return false;
}

boost::weak_ptr<RequestHandle> Manager::StartRequest(int presetType, const Params &params, int mode,
                                                     float totalDuration, int unknown, int pad) {
    boost::shared_ptr<RequestHandle> handle;
    if (IsValidPad(pad)) {
        handle = boost::shared_ptr<RequestHandle>(new RequestHandle);
        if (pad == PAD_ALL) {
            for (int i = 0; i < m_activeCount; i++) {
                AddRequest(handle, GetUnitIndex(i), presetType, params, mode, totalDuration,
                           unknown);
            }
        } else {
            AddRequest(handle, GetUnitIndex(pad), presetType, params, mode, totalDuration, unknown);
        }
    }
    return handle;
}

boost::weak_ptr<RequestHandle> Manager::StartRequestWithPos(int presetType, const Params &params,
                                                            const Vector3 &position, int mode,
                                                            float totalDuration, int unknown,
                                                            int pad) {
    boost::shared_ptr<RequestHandle> handle;
    if (IsValidPad(pad) && m_state == STATE_RUNNING) {
        handle = boost::shared_ptr<RequestHandle>(new RequestHandle);
        if (pad == PAD_ALL) {
            for (int i = 0; i < m_activeCount; i++) {
                AddRequestWithPos(handle, GetUnitIndex(i), presetType, params, position, mode,
                                  totalDuration, unknown);
            }
        } else {
            AddRequestWithPos(handle, GetUnitIndex(pad), presetType, params, position, mode,
                              totalDuration, unknown);
        }
    }
    return handle;
}

/* Matching workaround: stand-in for a function that the linker removed from the shipped binary (its
 * name and body are unknown). The compiler writes its copy of an inline function behind the first
 * function that uses it. The copies with which a RequestHandle is created and returned (USA
 * (GUPE8P) 0x8034AD40 to 0x8034AF24) stand behind AddRequest and its own copies, in front of
 * StartRequestWithPos, so another function that used them was defined here. The PS2 release
 * (SLUS-21261) has the handle's copies (0x655890 and 0x655960) in front of StartRequestWithPos
 * (0x655970) too, although only that function and StartRequest behind it use them. Revisit if the
 * original function is found. */
boost::weak_ptr<RequestHandle> UnkDeadStripped_8034AD40() {
    boost::shared_ptr<RequestHandle> handle;
    handle = boost::shared_ptr<RequestHandle>(new RequestHandle);
    return handle;
}

void Manager::AddRequest(boost::shared_ptr<RequestHandle> handle, int unit, int presetType,
                         const Params &params, int mode, float totalDuration, int unknown) {
    boost::shared_ptr<Request> request = boost::shared_ptr<Request>(new Request(
        handle, unit, Request::TYPE_NORMAL, presetType, params, mode, totalDuration, unknown));
    GetUnit(unit)->Add(request);
    handle->Add(request);
}

void Manager::AddRequestWithPos(boost::shared_ptr<RequestHandle> handle, int unit, int presetType,
                                const Params &params, const Vector3 &position, int mode,
                                float totalDuration, int unknown) {
    boost::shared_ptr<Request> request = boost::shared_ptr<Request>(new RequestWithPos(
        handle, unit, presetType, params, position, mode, totalDuration, unknown));
    GetUnit(unit)->Add(request);
    handle->Add(request);
}

void Manager::Stop(boost::shared_ptr<RequestHandle> &handle) {
    for (std::vector<boost::weak_ptr<Request> >::iterator it = handle->m_requests.begin();
         it != handle->m_requests.end(); ++it) {
        if (!it->expired()) {
            boost::shared_ptr<Request> request = it->lock();
            GetUnit(request->m_unit)->Remove(request);
        }
    }
}

} // namespace Vibration
