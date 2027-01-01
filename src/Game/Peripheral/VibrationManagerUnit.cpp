#include "Game/Math/MetersToUnits.h"
#include "Game/Peripheral/Vibration.h"
#include "Game/Common/CharInfo.h"
#include "Game/Player/PlayerManager.h"
#include <algorithm>

namespace Vibration {

/* Below this distance a position request vibrates at full strength (name inferred). */
static const float s_nearDistance = MetersToUnits(5.0f);
/* Beyond this distance a position request does not vibrate (name inferred). */
static const float s_farDistance = MetersToUnits(25.0f);

/* remove_if predicate: true for a request whose active flag is clear (name inferred). */
static bool IsInactive(const boost::shared_ptr<Request> &request) {
    return !request->m_active;
}

/* The strength factor for a request at position felt at target: 1 up to s_nearDistance, 0
 * beyond s_farDistance and linear in between (name inferred). */
static float GetDistanceRate(const Vector3 &position, const Vector3 &target) {
    float distance = (position - target).Length();
    if (distance > s_farDistance) {
        return 0.0f;
    }
    if (distance < s_nearDistance) {
        return 1.0f;
    }
    return 1.0f - (distance - s_nearDistance) / (s_farDistance - s_nearDistance);
}

/* The state behind one ManagerUnit (0x18 bytes; Impl and member names inferred). */
class ManagerUnit::Impl {
  public:
    typedef std::list<boost::shared_ptr<Request> > RequestList;

    explicit Impl(int pad);
    ~Impl();

    /* Empties the request list and stops the motor (name inferred). */
    void Stop();
    /* Called during startup from ManagerUnit::Init; forwards to Stop (name inferred). */
    void Init();
    /* Inserts request into the list (name inferred). */
    void Add(boost::shared_ptr<Request> request);
    /* Removes request from the list (name inferred). */
    void Remove(boost::shared_ptr<Request> request);
    /* Updates every request, adds up their strengths and starts or stops the motor (name
     * inferred). state is the manager's state; position requests are weighted by distance only
     * while it is Manager::STATE_RUNNING. */
    void Update(float dt, int state);

    /* 0x00 */ int m_pad;
    /* The character whose distance weights position requests; -1 for none (name inferred). */
    /* 0x04 */ int m_character;
    /* 0x08 */ RequestList m_requests;
    /* 0x14 */ Server *m_server;
};
CHECK_SIZEOF(ManagerUnit::Impl, 0x18);

ManagerUnit::Impl::Impl(int pad) : m_pad(pad), m_character(-1), m_server(NULL) {
    m_requests.clear();
#ifdef PLATFORM_PS2
    m_server = new ServerPS2(pad);
#else
    m_server = new ServerGC(pad);
#endif
}

ManagerUnit::Impl::~Impl() {
    m_requests.clear();
    if (m_server) {
        delete m_server;
    }
    m_server = NULL;
}

void ManagerUnit::Impl::Init() {
    Stop();
}

void ManagerUnit::Impl::Add(boost::shared_ptr<Request> request) {
    RequestList::iterator position =
        std::upper_bound(m_requests.begin(), m_requests.end(), request);
    m_requests.insert(position, request);
}

void ManagerUnit::Impl::Remove(boost::shared_ptr<Request> request) {
    m_requests.remove(request);
}

void ManagerUnit::Impl::Stop() {
    m_requests.clear();
    if (m_server) {
        m_server->Stop();
    }
}

void ManagerUnit::Impl::Update(float dt, int state) {
    float left = 0.0f;
    float right = left;
    bool vibrating = false;
    if (!g_tasksPaused && !m_requests.empty()) {
        bool hasCharacter = false;
        boost::shared_ptr<CharInfo> character;
        if (state == Manager::STATE_RUNNING && m_character != -1) {
            PlayerManager *manager = PlayerManager::Instance();
            character = manager->GetPlayerByUser(m_character).lock();
            if (character) {
                hasCharacter = true;
            }
        }
        for (RequestList::iterator it = m_requests.begin(); it != m_requests.end(); it++) {
            (*it)->Update(dt);
            if ((*it)->m_type == Request::TYPE_WITH_POS) {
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
    if (m_server) {
        if (vibrating) {
            m_server->Start(left, right);
        } else {
            m_server->Stop();
        }
        m_server->Update(dt);
    }
}

ManagerUnit::ManagerUnit(int pad) : m_impl(new Impl(pad)) {}

ManagerUnit::~ManagerUnit() {}

void ManagerUnit::Init() {
    m_impl->Init();
}

void ManagerUnit::Update(float dt, int state) {
    m_impl->Update(dt, state);
}

void ManagerUnit::SetCharacter(int character) {
    m_impl->m_character = character;
}

void ManagerUnit::Add(boost::shared_ptr<Request> request) {
    m_impl->Add(request);
}

void ManagerUnit::Remove(boost::shared_ptr<Request> request) {
    m_impl->Remove(request);
}

void ManagerUnit::Stop() {
    m_impl->Stop();
}

} // namespace Vibration
