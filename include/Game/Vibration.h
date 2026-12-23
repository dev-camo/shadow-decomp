#ifndef GAME_VIBRATION_H
#define GAME_VIBRATION_H

/* Matching workaround: <list> and <vector> come before boost's headers. The compiler then writes
 * the manager's copy of vector::at behind the members of sp_counted_base_impl, as in the game (USA
 * (GUPE8P) 0x8034BE0C). Revisit if the original include order is found. */
#include <list>
#include <vector>
#include "Game/Singleton.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/Task.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The pad vibration (rumble) system. The class names Vibration::ManagerTask, ManagerUnit,
 * RequestHandle, Request, RequestWithPos, Server and ServerGC come from the RTTI and type-name
 * strings; member names are placeholders or inferred from behaviour, as marked. */
namespace Vibration {

class Request;

/* One vibration pattern (0x14 bytes; the request code reads one per kind from a table at USA
 * 0x8055F218). All five words are floats; a Request copies the pattern and starts from its
 * words at 0x0, 0x8 and 0x10. Meanings unknown. */
struct Params {
    /* 0x00 */ float field_0x0;
    /* 0x04 */ float field_0x4;
    /* 0x08 */ float field_0x8;
    /* 0x0C */ float field_0xC;
    /* 0x10 */ float field_0x10;
};
CHECK_SIZEOF(Params, 0x14);

/* Returns the pattern of the given kind from the table at USA 0x8055F218 (kind 0 to 12; the
 * kind is not checked). The name comes from an assertion of the North American Xbox release
 * (0x2A9D20), "Vibratin::GetPreset() Invalid PresetType:[%d]", which misspells the namespace. */
const Params &GetPreset(int kind);

/* The handle returned for a request: it keeps weak pointers to the requests made for it (one
 * per pad when the request goes to every pad). Its constructor is USA 0x8034E464; the rest of
 * the class is defined with the requests. */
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
 * unit). Type 0 is a plain request, type 1 a RequestWithPos. */
class Request {
  public:
    Request(boost::shared_ptr<RequestHandle> handle, int unit, int type, int arg3,
            const Params &params, int arg5, int arg6, float arg7);
    virtual ~Request();

    /* Advances the request by dt (USA 0x8034E0A8; name inferred). */
    void Update(float dt);
    /* Clears m_active (inline helper, name inferred; no out-of-line copy of its own).
     * Matching workaround: at the inline depth of 1, calling (*it)->Stop() in
     * Vibration::UnkUnitData_8034D030::Update keeps the inner std::list::iterator::operator* (USA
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
    /* 0 for a plain request, 1 for a RequestWithPos (name inferred). */
    /* 0x10 */ int m_type;
    /* 0x14 */ int field_0x14;
    /* 0x18 */ Params m_params;
    /* 0x2C */ int field_0x2C;
    /* 0x30 */ float field_0x30;
    /* 0x34 */ int field_0x34;
    /* Set by the constructor; a request whose flag is clear is dropped by the next update
     * (name inferred). */
    /* 0x38 */ bool m_active;
    /* The two strengths the unit adds up (from m_params.field_0x0 and field_0x8; names
     * inferred). */
    /* 0x3C */ float m_left;
    /* 0x40 */ float m_right;
    /* 0x44 */ float field_0x44;
    /* 0x48 */ float field_0x48;
};
CHECK_SIZEOF(Request, 0x4C);

/* A request whose strength falls off with the distance between position and the unit's
 * character (0x58 bytes). */
class RequestWithPos : public Request {
  public:
    RequestWithPos(boost::shared_ptr<RequestHandle> handle, int unit, int arg2,
                   const Params &params, const Vector3 &position, int arg5, int arg6, float arg7);
    virtual ~RequestWithPos();

    /* 0x4C */ Vector3 m_position;
};
CHECK_SIZEOF(RequestWithPos, 0x58);

/* Drives the motor of one pad (ServerGC on the GameCube; vtable slots from the calls in
 * UnkUnitData_8034D030::Update; names inferred). */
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
    /* Clears the flags and sets both floats to 0.0f (USA (GUPE8P) 0x8034F178). */
    explicit ServerGC(int pad);
    virtual ~ServerGC();
    /* Applies the last Start or Stop to the motor once the pad is connected (bits 1 and 0 of
     * field_0x8: a stop or a start is pending; bit 2: the motor was driven; dt is unused). */
    virtual void Update(float dt);
    /* Records the sum of the two strengths: above 0.8 the motor runs (bit 3), from 0.2 it is
     * pulsed whenever the accumulated strength in field_0x10 passes 0.8 (bit 4), below 0.2 it
     * stays off. Ignored while a stop is pending. */
    virtual void Start(float left, float right);
    /* Requests a hard stop of the motor and clears the strengths. */
    virtual void Stop();

    /* 0x08 */ UnkBitFlagWord<unsigned long> field_0x8;
    /* 0x0C */ float field_0xC;
    /* 0x10 */ float field_0x10;
};
CHECK_SIZEOF(ServerGC, 0x14);

/* The state behind one ManagerUnit (0x18 bytes; placeholder name after its constructor, the
 * class has no RTTI). */
class UnkUnitData_8034D030 {
  public:
    typedef std::list<boost::shared_ptr<Request> > RequestList;

    explicit UnkUnitData_8034D030(int pad);
    ~UnkUnitData_8034D030();

    /* Empties the request list and stops the motor (name inferred). */
    void Stop();
    /* Calls Stop (USA 0x8034CE84; what distinguishes the two callers is unknown). */
    void fn_8034CE84();
    /* Inserts request into the list (name inferred). */
    void Add(boost::shared_ptr<Request> request);
    /* Removes request from the list (name inferred). */
    void Remove(boost::shared_ptr<Request> request);
    /* Updates every request, adds up their strengths and starts or stops the motor (name
     * inferred). state is the manager's state; position requests are weighted by distance only
     * while it is 1. */
    void Update(int state, float dt);

    /* 0x00 */ int m_pad;
    /* The character whose distance weights position requests; -1 for none (name inferred). */
    /* 0x04 */ int m_character;
    /* 0x08 */ RequestList m_requests;
    /* 0x14 */ Server *m_server;
};
CHECK_SIZEOF(UnkUnitData_8034D030, 0x18);

/* One pad's vibration state (Vibration::ManagerUnit). It only owns its data: the destructor is the
 * scoped_ptr's, which passes the data to boost::checked_delete. */
class ManagerUnit {
  public:
    explicit ManagerUnit(int pad);
    ~ManagerUnit();

    void Stop();
    void fn_8034C7EC();
    void Add(boost::shared_ptr<Request> request);
    void Remove(boost::shared_ptr<Request> request);
    void SetCharacter(int character);
    void Update(int state, float dt);

    /* 0x00 */ boost::scoped_ptr<UnkUnitData_8034D030> m_data;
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

    Manager();
    ~Manager();

    /* Requests pattern params on pad (-2 for every active pad) at position; only while the
     * manager runs. Returns the handle of the requests (empty when nothing was requested). */
    boost::weak_ptr<RequestHandle> fn_8034AF24(int arg0, const Params &params,
                                               const Vector3 &position, int arg3, int arg4, int pad,
                                               float arg6);
    /* Requests pattern params on pad (-2 for every active pad). */
    boost::weak_ptr<RequestHandle> fn_8034B0A8(int arg0, const Params &params, int arg2, int arg3,
                                               int pad, float arg5);
    /* Removes the live requests of handle from their units (name inferred). The reference is not
     * const: with a const one the compiler loads the pointer (USA (GUPE8P) 0x8034A430) before it
     * saves the parameter. */
    void Stop(boost::shared_ptr<RequestHandle> &handle);

    void Update(float dt);
    void StopAll();
    void Reset();
    void Start();
    void fn_8034B4F4();

    /* 0 while stopped, 1 while running (name inferred). */
    /* 0x00 */ int m_state;
    /* The number of units in use: 1, or 2 in two-player stages (name inferred). */
    /* 0x04 */ int m_activeCount;
    /* 0x08 */ ManagerTask *m_task;
    /* 0x0C */ UnitList m_units;

  private:
    void AddRequestWithPos(boost::shared_ptr<RequestHandle> handle, int unit, int arg2,
                           const Params &params, const Vector3 &position, int arg5, int arg6,
                           float arg7);
    void AddRequest(boost::shared_ptr<RequestHandle> handle, int unit, int arg2,
                    const Params &params, int arg4, int arg5, float arg6);
    bool IsValidPad(int pad);
    boost::shared_ptr<ManagerUnit> &GetUnit(int index);
    int GetUnitIndex(int pad);
};
CHECK_SIZEOF(Manager, 0x18);

/* Passed by the request code to RequestHandle's list (USA 0x805FA370; name and meaning
 * unknown: the value is 2, as many as the manager's units). */
extern const int lbl_805FA370;

} // namespace Vibration

#endif
