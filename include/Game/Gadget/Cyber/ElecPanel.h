#ifndef GAME_GADGET_CYBER_ELECPANEL_H
#define GAME_GADGET_CYBER_ELECPANEL_H

#include <set>
#include <dolphin/types.h>
#include "Game/Gadget/Gadget.h"
#include "Game/Set/SetAdapterState.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;
class ColliDetectArgs;
class GadgetCharCollision;
class GadgetCharInfo;
class GadgetModelInfo;
class Task;
class SetAdapter;
namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

/* The gadget parameters in the order of the descriptor's table. */
struct ElecPanelParams {
    ElecPanelParams()
        : colour(0), type(0), accel(0.0f), moveVectorX(0.0f), moveVectorY(0.0f), moveVectorZ(0.0f) {
    }

    /* 0x00 */ s32 colour; /* "Color": ElecPanel::Colour values */
    /* 0x04 */ s32 type;   /* "Type": ElecPanel::Type values */
    /* 0x08 */ f32 accel;  /* "Accell" */
    /* 0x0C */ f32 moveVectorX;
    /* 0x10 */ f32 moveVectorY;
    /* 0x14 */ f32 moveVectorZ;
};
CHECK_SIZEOF(ElecPanelParams, 0x18);

/* The state that the owner keeps between the creations of a switch panel (class name from RTTI,
 * derived from SetAdapterState; the member name is inferred): the panel's colour. */
class ElecPanelData : public SetAdapterState {
  public:
    ElecPanelData() {}
    virtual ~ElecPanelData() {}

    /* 0x4 */ s32 m_colour;
};
CHECK_SIZEOF(ElecPanelData, 0x8);

/* ElecPanel (class name from RTTI; the gadget's descriptor is "ELEC_PANEL"): the gadget of the
 * PANEL.BIN model. A switch panel keeps its colour in the owner's ElecPanelData. Member names,
 * and the method names marked "(name inferred)", are not original. */
class ElecPanel : public Gadget {
  public:
    /* Panel types (names from s_typeLabels: "Type : switch", "Type : move"; m_type stays s32
     * because the PS2 release SLUS-21261 accesses it as a 4-byte word at 0x52DAF8, 0x52DC90,
     * 0x52DEE4, and 0x52E0D8). */
    enum Type { TYPE_SWITCH = 0, TYPE_MOVE = 1 };

    /* Panel colours (names from s_colourLabels: "Color : Red" through "Color : Blue"; m_colour
     * stays s32 because the PS2 release SLUS-21261 accesses it as a 4-byte word at 0x52DB5C,
     * 0x52DB64, 0x52DC14, and 0x52DF2C). */
    enum Colour {
        COLOUR_RED = 0,
        COLOUR_YELLOW = 1,
        COLOUR_GREEN = 2,
        COLOUR_BLUE = 3,
        COLOUR_COUNT = 4
    };

    /* Move-panel states (names inferred from ReadOwner and UpdateBody; four-byte enumeration in
     * the GameCube builds, single-byte enumeration in the PS2 release SLUS-21261 at 0x52DAFC,
     * 0x52DD3C, 0x52DE6C, and 0x52E0EC). */
    enum MoveState {
        MOVE_STATE_WAIT = 0,
        MOVE_STATE_INIT = 1,
        MOVE_STATE_MOVING = 2,
        MOVE_STATE_ARRIVED = 3
    };

    ElecPanel(Task *parent, SetAdapter *owner);
    virtual ~ElecPanel();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Descriptor hooks (names inferred): Initialize loads "PANEL.BIN", collects owners into
     * ElecPanelManager and creates ElecPanelManagerTask once; Finalize deletes the manager task
     * and clears the manager. */
    static void Initialize();
    static void Finalize();
    /* Creates the panel gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Reads the position, the rotation, the parameters and the com id from the owner, copies the
     * type and sets m_moveState to MOVE_STATE_INIT (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* When there is a model, places it at the character info's position and rotation (name
     * inferred). */
    void UpdateModelMatrix();
    /* Advances m_colour (red, yellow, green, blue, then red again), reloads the model's colour,
     * queues the panel's group for the manager's check and plays the colour's sound (name
     * inferred). */
    void NextColour();
    /* The attack object's callback (name inferred). */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The collision object's callbacks for each hit and for the end of the hits (names
     * inferred). */
    void OnCollision(ColliDetectArgs &args);
    void OnCollisionEnd(ColliDetectArgs &args);

    static const char *s_name;

    /* 0x30 */ s32 m_type; /* copy of m_params.type (Type values) */
    /* 0x34 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x3C */ GadgetModelInfo *m_model;
    /* 0x40 */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
    /* 0x48 */ ElecPanelParams m_params;
    /* A move panel's state: MOVE_STATE_INIT sets up the move (ReadOwner sets it), MOVE_STATE_WAIT
     * waits for the com id, MOVE_STATE_MOVING moves, MOVE_STATE_ARRIVED has arrived. */
    /* 0x60 */ MoveState m_moveState;
    /* 0x64 */ Vector3 m_velocity;
    /* 0x70 */ Vector3 m_acceleration; /* the move vector's direction times m_params.accel */
    /* 0x7C */ f32 m_moveDistance;     /* the move vector's length, squared */
    /* The owner's com id (SetAdapter::GetComId), which is the panel's group in ElecPanelManager. */
    /* 0x80 */ u8 m_comId;
    /* The panel's current colour (Colour values); the manager compares it between the panels of a
     * group. */
    /* 0x84 */ s32 m_colour;
    /* Cooldown timer (seconds): set to 0.3333 by OnCollision and OnCollisionEnd, counted down to 0
     * in UpdateBody (for a move panel, only while waiting in MOVE_STATE_WAIT); blocks colour
     * changes while above 0. */
    /* 0x88 */ f32 m_cooldownTimer;
    /* Fade progress from 0 to 1 once m_comId's switch state is 1; scales the "mat" RGBA by 255. */
    /* 0x8C */ f32 m_activeFade;
    /* Set to true after NextColour in OnCollision or OnDamage to prevent a second switch before
     * UpdateBody clears it to false (uninitialized in matching builds; see constructor). */
    /* 0x90 */ bool m_changedThisFrame;
    /* The players that touched the panel in the last OnCollision and those that have hit it since:
     * they do not switch it again. UpdateBody empties it while m_cooldownTimer is 0 (for a move
     * panel, only while waiting in MOVE_STATE_WAIT). */
    /* 0x94 */ std::set<boost::weak_ptr<CharInfo> > m_touchingChars;
};
CHECK_SIZEOF_GC(ElecPanel, 0xA0);
CHECK_SIZEOF_PS2(ElecPanel, 0xC0);

#endif
