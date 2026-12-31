#ifndef GAME_CAMERA_CAMERAMANAGER_H
#define GAME_CAMERA_CAMERAMANAGER_H

#include "Game/Camera/CameraManagerUnit.h"
#include "Game/Camera/CameraShakeType.h"
#include "Game/Camera/CameraTargetInfo.h"
#include "Game/Camera/CameraView.h"
#include "Game/System/Singleton.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"
#include <vector>

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraFactory;

/* The camera manager (name inferred from CameraManagerUnit, which RTTI names). It owns one camera
 * unit for each of the two players and passes the calls of the game on to the unit with the given
 * index. The Singleton base is inferred from Instance (USA (GUPE8P) 0x80009548) and the location of
 * its cached pointer. CameraModeMtnViewer emits the pointer at 0x805EDF94 without calling Instance.
 * CameraModeStop holds the first call and the guard at 0x805EDF98. Instance constructs the manager
 * at 0x8056EE14 and registers its destructor on first use.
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
class CameraManager
    : public Sonicteam::System::Singleton<CameraManager,
                                          Sonicteam::System::CreateStatic<CameraManager> > {
  public:
    CameraManager();
    ~CameraManager();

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
     * ApplyCameraMotion calls SetPoints, SetRoll and SetViewAngle; the linker removed the other
     * four. The E3 2005 prototype (G9SJ8P), where the functions have no index, still has SetEye at
     * 0x8001CE60, SetAngles at 0x8001CAC4 and SetViewAngles at 0x8001C858, among the others in the
     * order given here. SetLook is inferred from the copies of the camera mode's functions, which
     * each follow the first function that calls them: those of SetLook and SetEye stand behind
     * SetPoints (USA (GUPE8P) 0x8000DB50 and 0x8000DB78) and that of SetViewAngles in front of
     * SetViewAngle (0x8000D968), where the removed functions were. */
    void SetEye(const Vector3 &eye, int index);
    void SetLook(const Vector3 &look, int index);
    void SetPoints(const Vector3 &eye, const Vector3 &look, int index);
    void SetRoll(float roll, int index);
    void SetAngles(const Angle3 &angles, int index);
    void SetViewAngle(float angle, int index);
    void SetViewAngles(const ViewAngles &angles, int index);

    boost::shared_ptr<CameraRequest> GetRequest(int index) {
        return GetUnit(index)->GetRequest();
    }

    /* The unit's view, its parts and its matrices. */
    const CameraView &GetView(int index) {
        return GetUnit(index)->m_view;
    }

    const Vector3 &GetEye(int index) {
        return GetUnit(index)->m_view.GetEye();
    }

    const Vector3 &GetLook(int index) {
        return GetUnit(index)->m_view.GetLook();
    }

    const ViewAngles &GetViewAngles(int index) {
        return GetUnit(index)->m_view.GetViewAngles();
    }

    Angle3 GetAngles(int index) {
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
        return GetUnit(index)->m_controlView.GetDirection();
    }

    CameraTargetInfo *GetTargetInfo(int index) {
        return GetUnit(index)->m_targetInfo;
    }

    /* Copies info into the unit's target information. info must be of the same class, because the
     * copy includes the members of the derived class. */
    void SetTargetInfo(int index, const CameraTargetInfo &info) {
        GetUnit(index)->m_targetInfo->Copy(&info);
    }

    /* The unit's state at the end of its last update. */
    const CameraSnapshot &GetSnapshot(int index) {
        return GetUnit(index)->m_snapshot;
    }

    /* Creates the camera modes, the adjusters and the units' target information. */
    /* 0x00 */ CameraFactory *m_factory;
    /* 0x04 */ std::vector<boost::shared_ptr<CameraManagerUnit> > m_units;
};
CHECK_OFFSETOF(CameraManager, m_factory, 0x0);
CHECK_OFFSETOF(CameraManager, m_units, 0x4);
CHECK_SIZEOF(CameraManager, 0x10);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
