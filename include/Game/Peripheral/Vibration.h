#ifndef GAME_PERIPHERAL_VIBRATION_H
#define GAME_PERIPHERAL_VIBRATION_H

/* Matching workaround: <list> and <vector> come before boost's headers. The compiler then writes
 * the manager's copy of vector::at behind the members of sp_counted_base_impl, as in the game (USA
 * (GUPE8P) 0x8034BE0C). Revisit if the original include order is found. */
#include <list>
#include <vector>
#include "Game/System/Singleton.h"
#include "Game/System/BitSet.h"
#include "Game/System/Task.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "Game/Peripheral/VibrationRequest.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The pad vibration (rumble) system. The class names Vibration::ManagerTask, ManagerUnit,
 * RequestHandle, Request, RequestWithPos, Server, ServerGC and ServerPS2 come from the RTTI and
 * type-name strings. Member names are placeholders or inferred from behaviour, as marked. */
namespace Vibration {

class Request;

/* One vibration pattern (0x14 bytes; the preset table s_presets has 13 entries). All five words
 * are floats; a Request starts from leftStrength, rightStrength and duration and subtracts
 * leftDecay and rightDecay after the first update. Struct and member names inferred from
 * Request::Update and VibrationParams.cpp. */
struct Params {
    /* 0x00 */ float leftStrength;
    /* 0x04 */ float leftDecay;
    /* 0x08 */ float rightStrength;
    /* 0x0C */ float rightDecay;
    /* 0x10 */ float duration;
};
CHECK_SIZEOF(Params, 0x14);

/* Returns the pattern presetType of s_presets (0 to 12, not checked). The name comes from an
 * assertion of the North American Xbox release (0x2A9D20), "Vibratin::GetPreset() Invalid
 * PresetType:[%d]", which misspells the namespace. */
const Params &GetPreset(int presetType);

/* The handle returned for a request: it keeps weak pointers to the requests made for it (one
 * per pad when the request goes to every pad, reserving kMaxUnits slots). Its constructor is USA
 * 0x8034E464; the rest of the class is defined with the requests. */
class RequestHandle {
  public:
    RequestHandle();
    ~RequestHandle();

    /* Adds request to the list (USA 0x8034E31C; name inferred). */
    void Add(boost::weak_ptr<Request> request);

    /* 0x00 */ std::vector<boost::weak_ptr<Request> > m_requests;
};
CHECK_SIZEOF(RequestHandle, 0xC);

/* A request to vibrate one pad's unit (0x4C bytes; defined with the request code after this
 * unit). */
class Request {
  public:
    /* Stored in m_type (inferred; kept as int because the PS2 release SLUS-21261 loads m_type as
     * a 4-byte word at 0x658F04). */
    enum Type { TYPE_NORMAL = 0, TYPE_WITH_POS = 1 };

    /* Playback mode stored in m_mode (inferred; kept as int because the PS2 release SLUS-21261
     * loads m_mode as a 4-byte word at 0x657DC0). */
    enum Mode { MODE_ONCE = 0, MODE_LOOP = 1, MODE_LOOP_TIMED = 2 };

    Request(boost::shared_ptr<RequestHandle> handle, int unit, int type, int presetType,
            const Params &params, int mode, float totalDuration, int unknown);
    virtual ~Request();

    /* Advances the request by dt (USA 0x8034E0A8; name inferred). */
    void Update(float dt);
    /* Clears m_active (inline helper, name inferred; no out-of-line copy of its own).
     * Matching workaround: at the inline depth of 1, calling (*it)->Stop() in
     * Vibration::ManagerUnit::Impl::Update keeps the inner std::list::iterator::operator* (USA
     * (GUPE8P) 0x8034CBA4) and boost::shared_ptr<Request>::operator-> (USA 0x8034CB9C) out of line
     * in their original slots, whereas writing (*it)->m_active = false inlines both and leaves 74
     * of 77 functions matching (Update 137 vs 140 words). Vibration::Request::Update also calls
     * Stop() at its two clear sites with unchanged codegen. Revisit if the original deactivation
     * method is identified. */
    void Stop() {
        m_active = false;
    }

    /* 0x04 */ boost::shared_ptr<RequestHandle> m_handle;
    /* The unit (pad) index the request was made for (name inferred). */
    /* 0x0C */ int m_unit;
    /* Type value: TYPE_NORMAL for a plain Request, TYPE_WITH_POS for a RequestWithPos (name
     * inferred). */
    /* 0x10 */ int m_type;
    /* Preset index passed to the constructor; never read afterwards (name inferred from the
     * Xbox GetPreset() assertion's PresetType). */
    /* 0x14 */ int m_presetType;
    /* 0x18 */ Params m_params;
    /* Mode value: MODE_ONCE, MODE_LOOP or MODE_LOOP_TIMED (name inferred). */
    /* 0x2C */ int m_mode;
    /* Initial total duration passed for MODE_LOOP_TIMED; never read afterwards (name inferred). */
    /* 0x30 */ float m_totalDuration;
    /* Always passed 0 and never read. */
    /* 0x34 */ int field_0x34;
    /* Set by the constructor; a request whose flag is clear is dropped by the next update
     * (name inferred). */
    /* 0x38 */ bool m_active;
    /* The two strengths the unit adds up (from m_params.leftStrength and rightStrength; names
     * inferred). */
    /* 0x3C */ float m_left;
    /* 0x40 */ float m_right;
    /* Seconds left in the current pass of m_params (starts at m_params.duration; name inferred). */
    /* 0x44 */ float m_patternTimer;
    /* Seconds left in MODE_LOOP_TIMED before the request stops (starts at totalDuration; name
     * inferred). */
    /* 0x48 */ float m_totalTimer;
};
CHECK_SIZEOF(Request, 0x4C);

/* A request whose strength falls off with the distance between position and the unit's
 * character (0x58 bytes). */
class RequestWithPos : public Request {
  public:
    RequestWithPos(boost::shared_ptr<RequestHandle> handle, int unit, int presetType,
                   const Params &params, const Vector3 &position, int mode, float totalDuration,
                   int unknown);
    virtual ~RequestWithPos();

    /* 0x4C */ Vector3 m_position;
};
CHECK_SIZEOF_GC(RequestWithPos, 0x58);
CHECK_SIZEOF_PS2(RequestWithPos, 0x60);

/* Drives the motor of one pad (ServerGC on the GameCube; vtable slots from the calls in
 * ManagerUnit::Impl::Update; names inferred). */
class Server {
  public:
    /* Stores the vtable and the pad (USA (GUPE8P) 0x8034EE60). */
    explicit Server(int pad);
    virtual ~Server();
    /* The vtable at USA 0x8055F348 leaves these three slots empty. */
    virtual void Update(float dt) = 0;
    virtual void Start(float left, float right) = 0;
    virtual void Stop() = 0;

    /* 0x4 */ int m_pad;
};
CHECK_SIZEOF(Server, 0x8);

class ServerGC : public Server {
  public:
    /* Flag bits stored in m_flags (names inferred from ServerGC::Start, Stop and Update). */
    enum Flag {
        FLAG_START_PENDING = 0,
        FLAG_STOP_PENDING = 1,
        FLAG_MOTOR_DRIVEN = 2,
        FLAG_RUN = 3,
        FLAG_PULSE = 4
    };

    /* Clears m_flags and sets m_strength and m_pulseAccum to 0.0f (USA (GUPE8P) 0x8034F178). */
    explicit ServerGC(int pad);
    virtual ~ServerGC();
    /* Applies the last Start or Stop to the motor once the pad is connected (dt is unused). */
    virtual void Update(float dt);
    /* Records the sum of the two strengths in m_strength: above 0.8 the motor runs (FLAG_RUN),
     * from 0.2 it is pulsed whenever m_pulseAccum passes 0.8 (FLAG_PULSE), below 0.2 it stays
     * off. Ignored while FLAG_STOP_PENDING is set. */
    virtual void Start(float left, float right);
    /* Requests a hard stop of the motor and clears m_strength and m_pulseAccum. */
    virtual void Stop();

    /* 0x08 */ BitSet32 m_flags;
    /* 0x0C */ float m_strength;
    /* 0x10 */ float m_pulseAccum;
};
CHECK_SIZEOF(ServerGC, 0x14);

/* In the USA PS2 release (SLUS_212.61) the name is at 0x861CB0 and the vtable at 0x881560.
 * ManagerUnit::Impl allocates 0x14 bytes at 0x65947C. The call at 0x659490 goes to the
 * constructor at 0x65B650. Member and flag names are inferred from Start and Update. */
class ServerPS2 : public Server {
  public:
    enum Flag {
        FLAG_START_PENDING = 0,
        FLAG_STOP_PENDING = 1,
        FLAG_MOTOR_DRIVEN = 2,
        FLAG_RUN = 3,
        FLAG_PULSE = 4
    };

    explicit ServerPS2(int pad);
    virtual ~ServerPS2();
    /* Sends the pending command when the pad is ready. A failed send leaves it pending. */
    virtual void Update(float dt);
    /* The left motor takes a strength. The right motor runs above 0.8, stays off below 0.1
     * and pulses when the sum of the strengths in between passes 0.8. */
    virtual void Start(float left, float right);
    virtual void Stop();

    /* 0x08 */ BitSet32 m_flags;
    /* 0x0C */ float m_strength;
    /* 0x10 */ float m_pulseAccum;
};
CHECK_SIZEOF_PS2(ServerPS2, 0x14);

/* One pad's vibration state (Vibration::ManagerUnit). It owns its 0x18-byte implementation object
 * (ManagerUnit::Impl, defined in VibrationManagerUnit.cpp; name inferred): the destructor is
 * the scoped_ptr's, which passes m_impl to boost::checked_delete. */
class ManagerUnit {
  public:
    class Impl;

    explicit ManagerUnit(int pad);
    ~ManagerUnit();

    void Stop();
    /* Called during startup from Manager::Init; forwards to Impl::Init (name inferred). */
    void Init();
    void Add(boost::shared_ptr<Request> request);
    void Remove(boost::shared_ptr<Request> request);
    void SetCharacter(int character);
    void Update(float dt, int state);

    /* 0x00 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(ManagerUnit, 0x4);

/* The task that updates the manager every frame (name "VibrationManager"). */
class ManagerTask : public Task {
  public:
    explicit ManagerTask(Task *parent);
    virtual ~ManagerTask();
    virtual void Update(float dt);
};
CHECK_SIZEOF(ManagerTask, 0x28);

/* The vibration manager (name inferred from Vibration::ManagerTask, ManagerUnit and the task
 * name "VibrationManager"). */
class Manager : public Sonicteam::System::Singleton<Manager> {
  public:
    typedef std::vector<boost::shared_ptr<ManagerUnit> > UnitList;

    /* Lifecycle state stored in m_state (inferred; kept as int because the PS2 release
     * SLUS-21261 loads m_state as a 4-byte word at 0x655E50). */
    enum State { STATE_STOPPED = 0, STATE_RUNNING = 1 };

    Manager();
    ~Manager();

    /* Requests pattern params on pad (PAD_ALL for every active pad) at position; only while the
     * manager runs. Returns the handle of the requests (empty when nothing was requested; name
     * inferred). */
    boost::weak_ptr<RequestHandle> StartRequestWithPos(int presetType, const Params &params,
                                                       const Vector3 &position, int mode,
                                                       float totalDuration, int unknown, int pad);
    /* Requests pattern params on pad (PAD_ALL for every active pad; name inferred). */
    boost::weak_ptr<RequestHandle> StartRequest(int presetType, const Params &params, int mode,
                                                float totalDuration, int unknown, int pad);
    /* Removes the live requests of handle from their units (name inferred). The reference is not
     * const: with a const one the compiler loads the pointer (USA (GUPE8P) 0x8034A430) before it
     * saves the parameter. */
    void Stop(boost::shared_ptr<RequestHandle> &handle);

    void Update(float dt);
    void StopAll();
    void Reset();
    void Start();
    /* Called once during startup from GameSystem; initializes every unit (name inferred). */
    void Init();

    /* STATE_STOPPED while stopped, STATE_RUNNING while running (name inferred). */
    /* 0x00 */ int m_state;
    /* The number of units in use: 1, or 2 in two-player stages (name inferred). */
    /* 0x04 */ int m_activeCount;
    /* 0x08 */ ManagerTask *m_task;
    /* 0x0C */ UnitList m_units;

  private:
    void AddRequestWithPos(boost::shared_ptr<RequestHandle> handle, int unit, int presetType,
                           const Params &params, const Vector3 &position, int mode,
                           float totalDuration, int unknown);
    void AddRequest(boost::shared_ptr<RequestHandle> handle, int unit, int presetType,
                    const Params &params, int mode, float totalDuration, int unknown);
    bool IsValidPad(int pad);
    boost::shared_ptr<ManagerUnit> &GetUnit(int index);
    int GetUnitIndex(int pad);
};
CHECK_SIZEOF(Manager, 0x18);

/* Number of ManagerUnit instances created by Manager and reserved by RequestHandle (2; USA
 * (GUPE8P) 0x805FA370; name inferred). */
extern const int kMaxUnits;

} // namespace Vibration

#endif
