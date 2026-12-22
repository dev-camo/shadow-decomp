#include "Game/Vibration.h"
#include "Game/CharInfo.h"
#include "Game/PlayerManage.h"
#include "Game/UnkManager_80074194.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include <algorithm>

namespace Vibration {

/* Matching workaround: the two distances are stored by this unit's static initialiser (USA
 * 0x8034DADC, from .sdata2 0x805FA388/0x805FA38C) and behave as const floats, as in the other
 * units that use this stand-in. Revisit when the original initialiser is found. */
/* Below this distance a position request vibrates at full strength (name inferred). */
static const float s_nearDistance = UnkStartupFloat_800E2570(50.0f).value;
/* Beyond this distance a position request does not vibrate (name inferred). */
static const float s_farDistance = UnkStartupFloat_800E2570(250.0f).value;

/* remove_if predicate: true for a request whose active flag is clear (name inferred). */
static bool IsInactive(const boost::shared_ptr<Request> &request) {
    return !request->m_active;
}

/* The strength factor for a request at position felt at target: 1 up to s_nearDistance, 0
 * beyond s_farDistance and linear in between (name inferred). */
static float GetDistanceRate(const Fn8040Vector3 &position, const Fn8040Vector3 &target) {
    float distance = fn_8040CF50(fn_8040CD74(&position, &target));
    if (distance > s_farDistance) {
        return 0.0f;
    }
    if (distance < s_nearDistance) {
        return 1.0f;
    }
    return 1.0f - (distance - s_nearDistance) / (s_farDistance - s_nearDistance);
}

UnkUnitData_8034D030::UnkUnitData_8034D030(int pad) : m_pad(pad), m_character(-1), m_server(NULL) {
    m_requests.clear();
    m_server = new ServerGC(pad);
}

/* Matching workaround: #pragma auto_inline on keeps boost::checked_delete<UnkUnitData_8034D030>
 * out of line in scoped_ptr::~scoped_ptr under -inline noauto (same pattern as
 * AirWingCamera.cpp and PlayerShadowTarget.cpp). Revisit if a cleaner inline trigger is found. */
#pragma auto_inline on
UnkUnitData_8034D030::~UnkUnitData_8034D030() {
    m_requests.clear();
    if (m_server != NULL) {
        delete m_server;
    }
    m_server = NULL;
}
#pragma auto_inline reset

void UnkUnitData_8034D030::fn_8034CE84() {
    Stop();
}

void UnkUnitData_8034D030::Add(boost::shared_ptr<Request> request) {
    RequestList::iterator position =
        std::upper_bound(m_requests.begin(), m_requests.end(), request);
    m_requests.insert(position, request);
}

void UnkUnitData_8034D030::Remove(boost::shared_ptr<Request> request) {
    m_requests.remove(request);
}

void UnkUnitData_8034D030::Stop() {
    m_requests.clear();
    if (m_server != NULL) {
        m_server->Stop();
    }
}

void UnkUnitData_8034D030::Update(int state, float dt) {
    float left = 0.0f;
    float right = left;
    bool vibrating = false;
    if (lbl_805EE1DC == 0 && !m_requests.empty()) {
        bool hasCharacter = false;
        boost::shared_ptr<CharInfo> character;
        if (state == 1 && m_character != -1) {
            UnkManager_80074194 *manager = UnkManager_80074194::Instance();
            character = fn_800A8C54(manager, m_character).lock();
            if (character) {
                hasCharacter = true;
            }
        }
        for (RequestList::iterator it = m_requests.begin(); it != m_requests.end(); it++) {
            (*it)->Update(dt);
            if ((*it)->m_type == 1) {
                if (hasCharacter) {
                    float rate = GetDistanceRate(
                        static_cast<const RequestWithPos *>((*it).get())->m_position,
                        character->m_position);
                    left += rate * (*it)->m_left;
                    right += rate * (*it)->m_right;
                } else {
                    (*it)->Stop();
                }
            } else {
                left += (*it)->m_left;
                right += (*it)->m_right;
            }
            vibrating = true;
        }
        m_requests.remove_if(IsInactive);
    }
    if (m_server != NULL) {
        if (vibrating) {
            m_server->Start(left, right);
        } else {
            m_server->Stop();
        }
        m_server->Update(dt);
    }
}

ManagerUnit::ManagerUnit(int pad) : m_data(new UnkUnitData_8034D030(pad)) {}

ManagerUnit::~ManagerUnit() {}

void ManagerUnit::fn_8034C7EC() {
    m_data->fn_8034CE84();
}

void ManagerUnit::Update(int state, float dt) {
    m_data->Update(state, dt);
}

void ManagerUnit::SetCharacter(int character) {
    m_data->m_character = character;
}

void ManagerUnit::Add(boost::shared_ptr<Request> request) {
    m_data->Add(request);
}

void ManagerUnit::Remove(boost::shared_ptr<Request> request) {
    m_data->Remove(request);
}

void ManagerUnit::Stop() {
    m_data->Stop();
}

} // namespace Vibration
