#ifndef GAME_ELECPANEL_H
#define GAME_ELECPANEL_H

#include <map>
#include <set>
#include <dolphin/types.h>
#include "Game/Gadget.h"
#include "Game/SetAdapterState.h"
#include "Game/Task.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;
class ColliDetectArgs;
class ElecPanelManagerTask;
class GadgetCharCollision;
class GadgetCharInfo;
class GadgetModelInfo;
class UnkGadgetOwner_800C9CD0;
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
    ElecPanel(Task *parent, UnkGadgetOwner_800C9CD0 *owner);
    virtual ~ElecPanel();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner);

    /* Reads the position, the rotation, the parameters and the tag from the owner, copies the
     * type and sets m_moveState to 1 (name inferred). */
    void ReadOwner(UnkGadgetOwner_800C9CD0 *owner);
    /* When there is a model, places it at the character info's position and rotation (name
     * inferred). */
    void UpdateModelMatrix();
    /* Advances m_colour (red, yellow, green, blue, then red again), reloads the model's colour,
     * queues the panel's group for the manager's check and plays the colour's sound (name
     * inferred). */
    void NextColour();
    /* The attack object's callback (name inferred). */
    void OnAttack(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The probe's callbacks for each hit and for the end of the hits (names inferred). */
    void OnCollision(ColliDetectArgs &args);
    void OnCollisionEnd(ColliDetectArgs &args);

    static const char *s_name;

    /* 0x30 */ s32 m_type; /* copy of m_params.type */
    /* 0x34 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x3C */ GadgetModelInfo *m_model;
    /* 0x40 */ boost::shared_ptr<GadgetCharCollision> m_collision;
    /* 0x48 */ ElecPanelParams m_params;
    /* A move panel's state: 1 set up the move (ReadOwner sets it), 0 wait for the com id,
     * 2 move, 3 arrived. */
    /* 0x60 */ s32 m_moveState;
    /* 0x64 */ Fn8040Vector3 m_velocity;
    /* 0x70 */ Fn8040Vector3 m_acceleration; /* the move vector's direction times m_params.accel */
    /* 0x7C */ f32 m_moveDistance;           /* the move vector's length */
    /* 0x80 */ u8 m_tag;                     /* copied from the owner */
    /* The panel's current colour; the manager compares it between the panels of a group. */
    /* 0x84 */ s32 m_colour;
    /* 0x88 */ f32 field_0x88;
    /* 0x8C */ f32 field_0x8C;
    /* 0x90 */ u8 field_0x90;
    /* 0x94 */ std::set<boost::weak_ptr<CharInfo> > field_0x94;
};
CHECK_SIZEOF(ElecPanel, 0xA0);

/* The constructor (0x8025BEEC) constructs the three containers and clears the word at 0x2C. The
 * third container is 0xC bytes (the word at 0x2C follows it), so it is a set, not a map. */
class UnkObject_8025BEEC {
  public:
    UnkObject_8025BEEC();

    /* For each group in field_0x20: when every registered panel of the group has the same colour,
     * sets the group's com id state to 1 and plays sound 0x7236. Then clears field_0x20
     * (behaviour from the body). */
    void fn_8025B4DC();
    /* Registers every gadget owner of type 0x7D2 (ELEC_PANEL) of com ids 1 to 255 in field_0x0
     * under its com id (behaviour from the body). */
    void fn_8025BE54();
    /* Registers panel in field_0x10 under its owner (behaviour from the body). */
    void fn_8025BDE0(ElecPanel *panel);
    /* Removes panel from field_0x10 (behaviour from the body). */
    void fn_8025BD5C(ElecPanel *panel);
    /* Removes owner from field_0x0 (behaviour from the body). */
    void fn_8025BB94(UnkGadgetOwner_800C9CD0 *owner);
    /* Adds group to field_0x20, the groups to check on the next update (behaviour from the body). */
    void fn_8025BAA8(u8 group);

    /* Empties the three containers (name inferred). */
    void Clear() {
        field_0x0.clear();
        field_0x10.clear();
        field_0x20.clear();
    }

    /* 0x00 */ std::multimap<u8, UnkGadgetOwner_800C9CD0 *> field_0x0;
    /* 0x10 */ std::map<UnkGadgetOwner_800C9CD0 *, ElecPanel *> field_0x10;
    /* 0x20 */ std::set<int> field_0x20;
    /* 0x2C */ ElecPanelManagerTask *field_0x2C;
};
CHECK_SIZEOF(UnkObject_8025BEEC, 0x30);

/* ElecPanelManagerTask (class name from its task name): checks the panel groups every update.
 * The data's field_0x2C points to it while it exists. */
class ElecPanelManagerTask : public Task {
  public:
    ElecPanelManagerTask(Task *parent);
    virtual ~ElecPanelManagerTask();
    virtual void Update(float dt);
};
CHECK_SIZEOF(ElecPanelManagerTask, 0x28);

#endif
