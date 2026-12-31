#ifndef GAME_GADGET_COMMON_SECRETDISK_H
#define GAME_GADGET_COMMON_SECRETDISK_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/GameInfo/GiMissionTarget.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace SecretDisk {

/* SecretDisk::SecretDisk (class name from RTTI): a gadget, in the namespace SecretDisk, that shows
 * the SECRETDISK.BIN model at the owner's position with a mission target (GiMissionTarget::Create)
 * above it. Once a player has touched the model, the gadget adds one to the count of the hero
 * mission if there is one, starts an effect 6 units below its position, plays a sound, calls
 * SetAdapter::DeactivateAndKeepState on its owner (through Gadget::DeactivateAndKeepState) and
 * marks itself finished (behaviour inferred). Method and member names are inferred. */
class SecretDisk : public Gadget {
  public:
    /* Gadget states (names inferred from CopyFromOwner, UpdateBody, and OnCollision; four-byte
     * enumeration in the GameCube builds, single-byte enumeration in the PS2 release (SLUS-21261)
     * at 0x5F8CB4 and 0x5F8CE0). */
    enum State { STATE_START = 0, STATE_WAITING = 1, STATE_COLLECTED = 2 };

    SecretDisk(Task *parent, SetAdapter *owner);
    virtual ~SecretDisk();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests SECRETDISK.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position and rotation into the gadget and resets m_state to STATE_START
     * (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model at the character info and, while there is one, the mission target
     * s_missionTargetHeight above the character info's position (name inferred). */
    void UpdateModelMatrix();
    /* The model's collision callback: in STATE_WAITING, the touch of a player moves the gadget to
     * STATE_COLLECTED (name inferred). */
    void OnCollision(ColliDetectArgs &args);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GiMissionTarget> m_missionTarget;
    /* 0x48 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x50 */ State m_state;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(SecretDisk, 0x58);

} // namespace SecretDisk

#endif
