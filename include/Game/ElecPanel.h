#ifndef GAME_ELECPANEL_H
#define GAME_ELECPANEL_H

#include <set>
#include <dolphin/types.h>
#include "Game/Gadget.h"
#include "Game/SetAdapterState.h"
#include "Game/fn_8040_vector_types.h"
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

    /* 0x00 */ s32 colour; /* "Color": 0 red, 1 yellow, 2 green, 3 blue */
    /* 0x04 */ s32 type;   /* "Type": 0 switch, 1 move */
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
 * and the method names marked "(name inferred)", are not original. Work in progress: the members
 * whose use is not yet known keep placeholder names. */
class ElecPanel : public Gadget {
  public:
    ElecPanel(Task *parent, SetAdapter *owner);
    virtual ~ElecPanel();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Descriptor hooks (names inferred): Initialize loads "PANEL.BIN", collects owners into
     * ElecPanelManager and creates ElecPanelManagerTask once; Finalize deletes the manager task
     * and clears the manager. */
    static void Initialize();
    static void Finalize();
    /* Creates the panel gadget under task root 11 (name inferred). */
    static void Create(SetAdapter *owner);

    /* Reads the position, the rotation, the parameters and the com id from the owner, copies the
     * type and sets m_moveState to 1 (name inferred). */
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
    /* The probe's callbacks for each hit and for the end of the hits (names inferred). */
    void OnCollision(ColliDetectArgs &args);
    void OnCollisionEnd(ColliDetectArgs &args);

    static const char *s_name;

    /* 0x30 */ s32 m_type; /* copy of m_params.type */
    /* 0x34 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x3C */ GadgetModelInfo *m_model;
    /* 0x40 */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
    /* 0x48 */ ElecPanelParams m_params;
    /* A move panel's state: 1 set up the move (ReadOwner sets it), 0 wait for the com id,
     * 2 move, 3 arrived. */
    /* 0x60 */ s32 m_moveState;
    /* 0x64 */ Vector3 m_velocity;
    /* 0x70 */ Vector3 m_acceleration; /* the move vector's direction times m_params.accel */
    /* 0x7C */ f32 m_moveDistance;     /* the move vector's length, squared */
    /* The owner's com id (SetAdapter::GetComId), which is the panel's group in ElecPanelManager. */
    /* 0x80 */ u8 m_comId;
    /* The panel's current colour; the manager compares it between the panels of a group. */
    /* 0x84 */ s32 m_colour;
    /* 0x88 */ f32 field_0x88;
    /* 0x8C */ f32 field_0x8C;
    /* 0x90 */ u8 field_0x90;
    /* 0x94 */ std::set<boost::weak_ptr<CharInfo> > field_0x94;
};
CHECK_SIZEOF(ElecPanel, 0xA0);

#endif
