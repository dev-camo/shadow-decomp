#ifndef GAME_SETCAMERATRIGGER_H
#define GAME_SETCAMERATRIGGER_H

#include "Game/CharInfo.h"
#include "Game/CharaColliBase.h"
#include "Game/PJSCameraTargetInfo.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

struct UnkSetCameraData_801C7D58;

/* Addresses in this header are USA (GUPE8P) ones. */

/* A camera set-data entry with the collision probe built from its shape (placeholder name after its
 * constructor; the original class is unknown). The function at 0x801C9B00 of the stage camera
 * manager (PJSCamera::StageCameraManager, RTTI type name at 0x804CF144) allocates one for each
 * entry whose flag test passes and keeps it in one of two vectors of pointers, chosen by whether
 * the entry's m_mode is zero. */
class UnkCameraTrigger_801C8AD0 {
  public:
    /* 0x801C8AD0: keeps data and builds the probe from its shape with fn_801C8470. data must not
     * be null: the constructor reads the shape through it. */
    explicit UnkCameraTrigger_801C8AD0(UnkSetCameraData_801C7D58 *data);
    /* 0x801C8A80. */
    ~UnkCameraTrigger_801C8AD0();

    /* 0x801C88A8 (name inferred): whether the character touches the probe. False when the entry's
     * SET_CAMERA_BIT_USE_COM_ID is set and the switch of the entry's m_comId is off
     * (SwitchManager), or when its SET_CAMERA_BIT_ONLY_GRAVITY is set and target's vector at 0x30
     * is not close to the direction that Gravity::Utility::GetVector returns for the m_uint of the
     * entry's mode parameters. Otherwise, for RANGE_PLANE, false unless useSegment is true, and
     * then whether the segment from the vector at 0xC of the player's previous record
     * (PlayerBase::GetHistoryRecord with 1) to the player's position touches the probe
     * (CharaColliManager::IsHit); for any other shape, whether a sphere of radius 0 at the
     * character's position touches it (CharaColliManager::IsHit). Unchecked preconditions: when
     * SET_CAMERA_BIT_ONLY_GRAVITY is set, target must not be null and that m_uint must be a valid
     * index of Gravity::Utility::GetVector's table (0 through 5); when the position test is
     * reached, charInfo must not be empty, and for RANGE_PLANE it must hold a Player::Player (the
     * cast is not checked); for RANGE_PLANE with useSegment true, PlayerBase::GetHistoryRecord must
     * also return a live previous record for index 1, because its vector at 0xC is read without a
     * null check (USA 0x801C8984). The parameter names are inferred. Not const: the original loads
     * m_data only after the four argument moves; with a const this the compiler moves that load
     * ahead of them. */
    bool CheckHit(boost::shared_ptr<CharInfo> charInfo,
                  const PJSCamera::PJSCameraTargetInfo *target, bool useSegment);

    /* 0x00 */ UnkSetCameraData_801C7D58 *m_data;
    /* 0x04 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probe;

  private:
    /* Reconstruction safeguards: the native copy and assignment are not recovered. */
    UnkCameraTrigger_801C8AD0(const UnkCameraTrigger_801C8AD0 &);
    UnkCameraTrigger_801C8AD0 &operator=(const UnkCameraTrigger_801C8AD0 &);
};
CHECK_SIZEOF(UnkCameraTrigger_801C8AD0, 0xC);

#endif
