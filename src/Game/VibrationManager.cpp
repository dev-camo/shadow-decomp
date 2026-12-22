#include "Game/Vibration.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkObject_80051734.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkTaskManager_8001C4F8.h"

namespace Vibration {

const int lbl_805FA370 = 2;

ManagerTask::ManagerTask(Task *parent) : Task(parent) {
    m_name = "VibrationManager";
    SetUpdateWhilePaused();
}

ManagerTask::~ManagerTask() {}

void ManagerTask::Update(float dt) {
    Vibration::Manager::Instance()->Update(dt);
}

Manager::Manager() : m_state(0), m_activeCount(1), m_task(NULL) {
    m_task = new ManagerTask(UnkTaskManager_8001C4F8::Instance()->GetLayer(4));
    m_units.reserve(2);
    for (int pad = 0; pad < 2; pad++) {
        m_units.push_back(boost::shared_ptr<ManagerUnit>(new ManagerUnit(pad)));
    }
}

Manager::~Manager() {
    m_units.clear();
    if (m_task != NULL) {
        delete m_task;
    }
    m_task = NULL;
}

void Manager::fn_8034B4F4() {
    for (UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
        (*it)->fn_8034C7EC();
    }
}

void Manager::Start() {
    StopAll();
    if (UnkObject_800B74B4::Instance()->FindRecord(-1)->field_0x8 & 4) {
        m_activeCount = 2;
    } else {
        m_activeCount = 1;
    }
    for (int i = 0; i < m_activeCount; i++) {
        GetUnit(UnkObjectSingleton_80051734::Instance()->field_0x11C[i])->SetCharacter(i);
    }
    m_state = 1;
}

void Manager::Reset() {
    for (UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
        (*it)->SetCharacter(-1);
    }
    StopAll();
    m_state = 0;
    m_activeCount = 1;
}

void Manager::StopAll() {
    for (UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
        (*it)->Stop();
    }
}

void Manager::Update(float dt) {
    for (UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
        (*it)->Update(m_state, dt);
    }
}

int Manager::GetUnitIndex(int pad) {
    if (m_state == 1) {
        UnkObject_80051734 *peripheral = UnkObjectSingleton_80051734::Instance();
        return peripheral->field_0x11C[pad];
    }
    return pad;
}

boost::shared_ptr<ManagerUnit> &Manager::GetUnit(int index) {
    return m_units.at(index);
}

bool Manager::IsValidPad(int pad) {
    if (lbl_8057D6A0.field_0x7C.enabled) {
        if (pad == -2) {
            return true;
        }
        if (pad >= 0 && pad < m_activeCount) {
            return true;
        }
    }
    return false;
}

boost::weak_ptr<RequestHandle> Manager::fn_8034B0A8(int arg0, const Params &params, int arg2,
                                                    int arg3, int pad, float arg5) {
    boost::shared_ptr<RequestHandle> handle;
    if (IsValidPad(pad)) {
        handle = boost::shared_ptr<RequestHandle>(new RequestHandle);
        if (pad == -2) {
            for (int i = 0; i < m_activeCount; i++) {
                AddRequest(handle, GetUnitIndex(i), arg0, params, arg2, arg3, arg5);
            }
        } else {
            AddRequest(handle, GetUnitIndex(pad), arg0, params, arg2, arg3, arg5);
        }
    }
    return handle;
}

boost::weak_ptr<RequestHandle> Manager::fn_8034AF24(int arg0, const Params &params,
                                                    const Fn8040Vector3 &position, int arg3,
                                                    int arg4, int pad, float arg6) {
    boost::shared_ptr<RequestHandle> handle;
    if (IsValidPad(pad) && m_state == 1) {
        handle = boost::shared_ptr<RequestHandle>(new RequestHandle);
        if (pad == -2) {
            for (int i = 0; i < m_activeCount; i++) {
                AddRequestWithPos(handle, GetUnitIndex(i), arg0, params, position, arg3, arg4,
                                  arg6);
            }
        } else {
            AddRequestWithPos(handle, GetUnitIndex(pad), arg0, params, position, arg3, arg4, arg6);
        }
    }
    return handle;
}

void Manager::AddRequest(boost::shared_ptr<RequestHandle> handle, int unit, int arg2,
                         const Params &params, int arg4, int arg5, float arg6) {
    boost::shared_ptr<Request> request =
        boost::shared_ptr<Request>(new Request(handle, unit, 0, arg2, params, arg4, arg5, arg6));
    GetUnit(unit)->Add(request);
    handle->Add(request);
}

void Manager::AddRequestWithPos(boost::shared_ptr<RequestHandle> handle, int unit, int arg2,
                                const Params &params, const Fn8040Vector3 &position, int arg5,
                                int arg6, float arg7) {
    boost::shared_ptr<Request> request = boost::shared_ptr<Request>(
        new RequestWithPos(handle, unit, arg2, params, position, arg5, arg6, arg7));
    GetUnit(unit)->Add(request);
    handle->Add(request);
}

void Manager::Stop(const boost::shared_ptr<RequestHandle> &handle) {
    for (std::vector<boost::weak_ptr<Request> >::iterator it = handle->m_requests.begin();
         it != handle->m_requests.end(); ++it) {
        if (!it->expired()) {
            boost::shared_ptr<Request> request = it->lock();
            GetUnit(request->m_unit)->Remove(request);
        }
    }
}

} // namespace Vibration
