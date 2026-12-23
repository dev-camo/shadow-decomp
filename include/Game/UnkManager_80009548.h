#ifndef GAME_UNKMANAGER_80009548_H
#define GAME_UNKMANAGER_80009548_H

#include "Game/CameraModeUser.h"
#include "Game/CameraShakeType.h"
#include "Game/CameraTargetInfo.h"
#include "Game/Singleton.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <list>
#include <vector>

template <class T> struct UnkPoint_80272EDC;

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraFactory;
class CameraManagerUnit;
class CameraShake;
} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

/* The member at 0xF8 of the camera manager's units (placeholder name; the original class is
 * unknown). PJSCamera::AdjustLinerLocal's UnkSlot1 subtracts its vector at 0x40 from the adjuster's
 * start point. The size follows from the unit, whose 0x144 bytes end with this member. */
struct UnkEntryPart_801CFA4C {
    /* Defined in Game/AdjustCosRot.cpp (USA (GUPE8P) 0x80359164 and 0x80359118); the destructor
     * destroys the view at 0x0. */
    UnkEntryPart_801CFA4C();
    ~UnkEntryPart_801CFA4C();

    /* The unit's view as of its last update (CameraManagerUnit::Update). */
    /* 0x00 */ UnkCameraModePoints_8000AA70 field_0x0;
    /* The start point's velocity at the last update (its change divided by dt; zero when dt is
     * near 0). */
    /* 0x34 */ Vector3 field_0x34;
    /* The first vector of the unit's target information at the last update. */
    /* 0x40 */ Vector3 field_0x40;
};
CHECK_OFFSETOF(UnkEntryPart_801CFA4C, field_0x34, 0x34);
CHECK_OFFSETOF(UnkEntryPart_801CFA4C, field_0x40, 0x40);
CHECK_SIZEOF(UnkEntryPart_801CFA4C, 0x4C);

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* SonicteamUSA::System::Camera::CameraManagerUnit (class name from RTTI): the camera of one
 * player. It keeps the camera modes and the requests for them, updates the current ones and holds
 * the resulting view. The method and member names are inferred from the function bodies. */
class CameraManagerUnit {
  public:
    CameraManagerUnit(int index);
    ~CameraManagerUnit();
    void Update(float dt);
    /* Returns the mode of the first (current) request; empty when there is no request
     * (behaviour from its body). The current request must be live. */
    boost::shared_ptr<CameraMode> GetMode();
    /* Returns whether the unit has any request (behaviour from its body). */
    bool HasRequest();
    /* Returns the first (current) request; empty when there is none (behaviour from its body). */
    boost::shared_ptr<CameraRequest> GetRequest();
    /* Removes request from the unit's requests (behaviour inferred; called when the last shared
     * pointer to the request is released). */
    void RemoveRequest(CameraRequest *request);
    /* Adds request, which fn_8026F464 has just created, to the unit's requests (behaviour from its
     * body). */
    void AddRequest(boost::shared_ptr<CameraRequest> request);
    /* Registers mode with the unit (behaviour from its body). */
    void AddMode(boost::shared_ptr<CameraMode> mode);
    /* Called before a mode of the unit is deleted (behaviour inferred from the modes' deleter). */
    void RemoveExpiredMode();

    /* Only enabled units are updated. The manager enables unit 0; unit 1 is enabled for the split
     * screen. */
    /* 0x00 */ bool m_enabled;
    /* 0x04 */ int m_index;
    /* The view of the current mode, after the adjuster and the shake. */
    /* 0x08 */ UnkCameraModePoints_8000AA70 m_view;
    /* The results of m_view's GetViewMatrix and GetMatrix. The first leads from the world to a
     * camera space that looks along -z, with x to the right. The second holds the camera's axes and
     * position in the world, with z in the viewing direction and x to the left, as fn_80271BA8
     * passes it to the RenderWare camera. They are not each other's inverse: x and z have opposite
     * signs. */
    /* 0x3C */ Matrix34 m_viewMatrix;
    /* 0x6C */ Matrix34 m_matrix;
    /* A copy of m_view that is only renewed while field_0xD0 is 0. The players' controls use its
     * direction. */
    /* 0x9C */ UnkCameraModePoints_8000AA70 field_0x9C;
    /* Cleared by the constructor (compared unsigned). */
    /* 0xD0 */ u32 field_0xD0;
    /* 0xD4 */ std::list<boost::weak_ptr<CameraMode> > m_modes;
    /* In order of fn_8000EC28; the first one is the current request. */
    /* 0xE0 */ std::list<boost::weak_ptr<CameraRequest> > m_requests;
    /* 0xEC */ boost::shared_ptr<CameraShake> m_shake;
    /* What the camera looks at. The manager's factory creates it, so its class is the game's:
     * PJSCamera::PJSCameraTargetInfo. The unit owns it. */
    /* 0xF4 */ CameraTargetInfo *m_targetInfo;
    /* 0xF8 */ UnkEntryPart_801CFA4C field_0xF8;
};
CHECK_OFFSETOF(CameraManagerUnit, m_view, 0x8);
CHECK_OFFSETOF(CameraManagerUnit, m_viewMatrix, 0x3C);
CHECK_OFFSETOF(CameraManagerUnit, m_matrix, 0x6C);
CHECK_OFFSETOF(CameraManagerUnit, field_0x9C, 0x9C);
CHECK_OFFSETOF(CameraManagerUnit, m_modes, 0xD4);
CHECK_OFFSETOF(CameraManagerUnit, m_requests, 0xE0);
CHECK_OFFSETOF(CameraManagerUnit, m_shake, 0xEC);
CHECK_OFFSETOF(CameraManagerUnit, m_targetInfo, 0xF4);
CHECK_OFFSETOF(CameraManagerUnit, field_0xF8, 0xF8);
CHECK_SIZEOF(CameraManagerUnit, 0x144);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

/* The camera manager (class name unknown). It owns one camera unit for each of the two players and
 * passes the calls of the game on to the unit with the given index. The Singleton base is inferred
 * from Instance (USA (GUPE8P) 0x80009548) and the location of its cached pointer.
 * CameraModeMtnViewer emits the pointer at 0x805EDF94 without calling Instance. CameraModeStop
 * holds the first call and the guard at 0x805EDF98. Instance constructs the manager at 0x8056EE14
 * and registers its destructor on first use.
 *
 * All member names are inferred from the bodies. That the functions are members, and that the index
 * comes last, is what the North American Xbox release shows: it passes the manager in ecx and the
 * index on the stack behind the other arguments (GetUnit 0x2A080, SetPoints 0x2A290, the two
 * StartShake 0x2A440 and 0x2A510). Only SetTargetInfo takes it first (USA (GUPE8P) 0x802979D0: the
 * index in r4, the information in r5). The members with a body here are inline functions: the image
 * has one copy of each, in the first file that calls it.
 *
 * The index must be 0 or 1 and the manager initialized; GetUnit aborts otherwise (vector::at).
 * Nothing checks that Initialize could allocate the units. The references that the getters return
 * point into the unit, which the manager keeps alive. */
class UnkManager_80009548
    : public Sonicteam::System::Singleton<UnkManager_80009548,
                                          Sonicteam::System::CreateStatic<UnkManager_80009548> > {
  public:
    typedef SonicteamUSA::System::Camera::CameraFactory CameraFactory;
    typedef SonicteamUSA::System::Camera::CameraManagerUnit CameraManagerUnit;
    typedef SonicteamUSA::System::Camera::CameraMode CameraMode;
    typedef SonicteamUSA::System::Camera::CameraRequest CameraRequest;
    typedef SonicteamUSA::System::Camera::CameraShakeType CameraShakeType;
    typedef SonicteamUSA::System::Camera::CameraTargetInfo CameraTargetInfo;

    UnkManager_80009548();
    ~UnkManager_80009548();

    /* Keeps the factory, creates the two units and enables the first one. Does nothing when the
     * manager has a factory already. factory must not be null: the units' constructors call it. */
    void Initialize(CameraFactory *factory);
    /* Updates the enabled units. */
    void Update(float dt);

    boost::shared_ptr<CameraManagerUnit> GetUnit(int index);

    void EnableUnit(int index) {
        GetUnit(index)->m_enabled = true;
    }

    void DisableUnit(int index) {
        GetUnit(index)->m_enabled = false;
    }

    /* Replaces the unit's shake (see CameraShake::Create). */
    void StartShake(float duration, CameraShakeType type, int index);
    void StartShake(float duration, float amplitude, float frequency, int index);
    void StopShake(int index);

    /* Each calls the function of the same name of the unit's camera mode, if it has one.
     * fn_80010010 calls SetPoints, SetRoll and SetViewAngle; the linker removed the other four.
     * The E3 2005 prototype (G9SJ8P), where the functions have no index, still has SetStart at
     * 0x8001CE60, SetAngles at 0x8001CAC4 and SetViewAngles at 0x8001C858, among the others in the
     * order given here. SetEnd is inferred from the copies of the camera mode's functions, which
     * each follow the first function that calls them: those of SetEnd and SetStart stand behind
     * SetPoints (USA (GUPE8P) 0x8000DB50 and 0x8000DB78) and that of SetViewAngles in front of
     * SetViewAngle (0x8000D968), where the removed functions were. */
    void SetStart(const Vector3 &start, int index);
    void SetEnd(const Vector3 &end, int index);
    void SetPoints(const Vector3 &start, const Vector3 &end, int index);
    void SetRoll(float roll, int index);
    void SetAngles(const UnkRotation3 &angles, int index);
    void SetViewAngle(float angle, int index);
    void SetViewAngles(const UnkViewAngles_80171D6C &angles, int index);

    boost::shared_ptr<CameraRequest> GetRequest(int index) {
        return GetUnit(index)->GetRequest();
    }

    /* The unit's view, its parts and its matrices. */
    const UnkCameraModePoints_8000AA70 &GetView(int index) {
        return GetUnit(index)->m_view;
    }

    const Vector3 &GetStart(int index) {
        return GetUnit(index)->m_view.GetStart();
    }

    const Vector3 &GetEnd(int index) {
        return GetUnit(index)->m_view.GetEnd();
    }

    const UnkViewAngles_80171D6C &GetViewAngles(int index) {
        return GetUnit(index)->m_view.GetViewAngles();
    }

    UnkRotation3 GetAngles(int index) {
        return GetUnit(index)->m_view.GetAngles();
    }

    const Matrix34 &GetViewMatrix(int index) {
        return GetUnit(index)->m_viewMatrix;
    }

    const Matrix34 &GetMatrix(int index) {
        return GetUnit(index)->m_matrix;
    }

    /* The direction that the players' controls refer to. */
    Vector3 GetDirection(int index) {
        return GetUnit(index)->field_0x9C.GetDirection();
    }

    CameraTargetInfo *GetTargetInfo(int index) {
        return GetUnit(index)->m_targetInfo;
    }

    /* Copies info into the unit's target information. info must be of the same class, because the
     * copy includes the members of the derived class (see CameraTargetInfo::UnkSlot1). */
    void SetTargetInfo(int index, const CameraTargetInfo &info) {
        GetUnit(index)->m_targetInfo->UnkSlot1(&info);
    }

    const UnkEntryPart_801CFA4C &GetField0xF8(int index) {
        return GetUnit(index)->field_0xF8;
    }

    /* Creates the camera modes, the adjusters and the units' target information. */
    /* 0x00 */ CameraFactory *m_factory;
    /* 0x04 */ std::vector<boost::shared_ptr<CameraManagerUnit> > m_units;
};
CHECK_OFFSETOF(UnkManager_80009548, m_factory, 0x0);
CHECK_OFFSETOF(UnkManager_80009548, m_units, 0x4);
CHECK_SIZEOF(UnkManager_80009548, 0x10);

extern "C" {
/* Returns position as projected for view, for example the manager's GetView (behaviour inferred: it
 * transforms position with the view's matrix, then divides x and y by z times the tangents of half
 * of each view angle, x negated, and by the two floats that fn_80272DB0 gives for arg2). arg2 is a
 * screen index from 0 to 4, or -1 for a scale of 1. The divisions are not checked: z, the tangents
 * and the scale must be nonzero. EnemyBaseAI's slot 0x1C tests whether a result lies within -1 to 1
 * in x and y and not above 0 in z. */
Vector3 fn_8000F57C(const UnkCameraModePoints_8000AA70 *view, const Vector3 *position, int arg2);
/* Converts position, in coordinates from -1 to 1, to a point in the rectangle of the given
 * screen (behaviour from its body). screen must be from 0 to 4. Coordinates are not clipped and
 * can fall outside the rectangle (truncation can bring a point just outside back to the edge);
 * the scaled offsets are converted to int, so they and their sums with the rectangle's origin
 * must fit in an int. */
UnkPoint_80272EDC<int> fn_8000F4A0(const Vector2 &position, int screen);
}

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* Returns where position appears on the screen of a user (behaviour inferred from its body): it
 * transforms position by the view matrix of the user's camera unit, divides the result's x and y by
 * its z times the tangents of half the two view angles (x by the negated product) and by the two
 * floats that fn_80272DB0 gives, converts them to screen coordinates with fn_8000F4A0 and returns
 * those as x and y with the result's negated z as z. The camera unit must be live and the user must
 * have a screen: fn_80271D8C gives -1 for user 1 in split mode 0, which cannot index the rectangle
 * table. The divisions are not checked, and coordinates are not clipped and can fall outside the
 * rectangle.
 *
 * Original name: the North American Xbox release gives the function's full name in the message of
 * its check (0x2D5D0), "Can't Calc 2D Pos.", which a user without a screen fails. */
Vector3 Transform3DTo2D(const Vector3 &position, int userId);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
