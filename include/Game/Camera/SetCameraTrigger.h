#ifndef GAME_CAMERA_SETCAMERATRIGGER_H
#define GAME_CAMERA_SETCAMERATRIGGER_H

#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Camera/PJSCameraTargetInfo.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace PJSCamera {

struct SetCameraData;

/* A set camera with the collision object of its range (names inferred). The stage camera manager
 * makes one for each entry that is meant for the present layout of the stage. Addresses are USA
 * (GUPE8P) ones. */
class SetCameraTrigger {
  public:
    explicit SetCameraTrigger(SetCameraData *data);
    ~SetCameraTrigger();

    /* 0x801C88A8: whether the character is in the camera's range. For a plane, whether the player
     * went through it since the last frame: it tests the line between their previous and their
     * present position, and returns false without testPlanes. For the other shapes it tests the
     * character's position. Always false while the switch of an entry with
     * SetCameraData::FLAG_USE_COM_ID is off, and while the target's up direction is not the one
     * that an entry with FLAG_ONLY_GRAVITY asks for.
     *
     * Not checked: a plane needs a Player::Player with a previous record, and FLAG_ONLY_GRAVITY an
     * index that Gravity::Utility::GetVector knows (0 to 5). Not const: the original loads m_data
     * only after the four argument moves, and with a const this the compiler moves that load ahead
     * of them. */
    bool CheckHit(boost::shared_ptr<CharInfo> charInfo, const PJSCameraTargetInfo *target,
                  bool testPlanes);

    /* 0x00 */ SetCameraData *m_data;
    /* 0x04 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;

  private:
    /* Reconstruction safeguards: the native copy and assignment are not recovered. */
    SetCameraTrigger(const SetCameraTrigger &);
    SetCameraTrigger &operator=(const SetCameraTrigger &);
};
CHECK_SIZEOF(SetCameraTrigger, 0xC);

} // namespace PJSCamera

#endif
