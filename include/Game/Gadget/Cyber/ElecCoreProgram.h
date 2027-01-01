#ifndef GAME_GADGET_CYBER_ELECCOREPROGRAM_H
#define GAME_GADGET_CYBER_ELECCOREPROGRAM_H

#include "Game/Gadget/Gadget.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Common/CharCommand.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/Target.h"
#include "Game/GameInfo/GiMissionTarget.h"
#include "rw/rwcore.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* ElecCoreProgram (class name from RTTI; the gadget's descriptor is "ELEC_CORE"): the core of the
 * electric circuit area, shown with the CORE.BIN model, a mission target (GiMissionTarget::Create)
 * and a Target. Five of its parts (ids 3 to 7) keep spinning; while it waits, its "mat1" material
 * pulses. An attack while it waits and no hit is being shown takes one of its 16 hits and flashes
 * its "mat2" material; otherwise the colour of "mat2" shows how many hits are left. When the last
 * hit is taken, its materials fade over one second while two of its parts change scale: part 0
 * first shrinks from 1.0 to 0.1 times its size over 0.2 seconds and then grows, and part 8 grows
 * from 1 times its size, along curves that reach 30 and 200 times the size at one second. The time
 * is tested before it is advanced, so the last scaling can evaluate the curves past one second and
 * overshoot those values. After that second it marks the dark mission as in progress and completes
 * it, if there is one that is not completed yet; then, in any case, it makes the pads vibrate and
 * finishes (behaviour inferred). Method and member names are inferred. */
class ElecCoreProgram : public Gadget {
  public:
    ElecCoreProgram(Task *parent, SetAdapter *owner);
    virtual ~ElecCoreProgram();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests CORE.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root. */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position and rotation into the character info. */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model at the character info's position, turned about the y axis by its rotation,
     * the Target at that position and the mission target 34 units above it. */
    void UpdateModelMatrix();
    /* Turns each spinning part (ids 3 to 7) about the z and x axes by its fixed angles and about
     * the y axis by its angle in m_partAngles, which advances by dt times its spin speed, on top
     * of the matrix its frame has when it is found. */
    void RotateParts(float dt);
    /* STATE_IDLE: advances m_time, pulses the "mat1" colour with a period of a third of a second
     * and, unless a hit is being shown, sets the "mat2" colour from the hits left (16 to 9, 8 to 2,
     * 1 or none); while a hit is shown it counts m_hitTime down to 0. */
    void UpdateIdle(float dt);
    /* STATE_BREAKING: advances m_time and fades the colours of the materials "mat1" to "mat5" over
     * the second after the last hit. */
    void UpdateBreakColors(float dt);
    /* STATE_BREAKING: scales the frames of parts 0 and 8 by a factor that m_time takes through
     * three linear stages, on top of the matrices the frames have when they are found. */
    void UpdateBreakScale();
    /* The character info's command handler; it ignores every command. */
    void OnCommand(CharCommand &command);
    /* The model attack object's callback. In STATE_IDLE with no hit being shown, it sets the "mat2"
     * colour, shows the hit for 0.05 seconds and takes one hit; the last hit enters STATE_BREAKING,
     * resets m_time, gets ATTACK_RESULT_DESTROYED and plays SE_Z2065_CWALL_BREAK, the others get
     * ATTACK_RESULT_DAMAGED and play SE_Z2064_CWALL_DAMAGE. In every other case the attack is
     * ignored (ATTACK_RESULT_IGNORED). */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* The values of m_state (names inferred). */
    enum State { STATE_IDLE = 0, STATE_BREAKING = 1 };

    static const char *s_name;

    /* 0x030 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x038 */ GadgetModelInfo *m_model;
    /* 0x03C */ boost::shared_ptr<Target> m_target;
    /* 0x044 */ State m_state; /* STATE_IDLE waiting for hits, STATE_BREAKING breaking (inferred) */
    /* 0x048 */ s32 m_hitsLeft;
    /* 0x04C */ u8 field_0x4C[0x4]; /* no code here touches it */
    /* The frames of the model parts by id, and copies of their matrices taken when they are found
     * (only ids 0 and 3 to 8 are used). */
    /* 0x050 */ RwFrame *m_partFrames[9];
    /* 0x074 */ RwMatrix m_partMatrices[9];
    /* 0x2B4 */ float m_partAngles[9]; /* the y angles of the spinning parts (ids 3 to 7) */
    /* 0x2D8 */ float m_time; /* the pulse time in STATE_IDLE, the break time in STATE_BREAKING */
    /* 0x2DC */ float m_hitTime; /* how long the current hit is still shown */
    /* 0x2E0 */ boost::shared_ptr<GiMissionTarget> m_missionTarget;
};
CHECK_SIZEOF_GC(ElecCoreProgram, 0x2E8);
CHECK_SIZEOF_PS2(ElecCoreProgram, 0x300);

#endif
