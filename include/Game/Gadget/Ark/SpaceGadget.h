#ifndef GAME_GADGET_ARK_SPACEGADGET_H
#define GAME_GADGET_ARK_SPACEGADGET_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Collision/CharaColliAttack.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* The gadget parameters in the order of the descriptor's table. ReadOwner converts the three
 * rotation speeds from degrees to radians after reading them. */
struct SpaceGadgetParams {
    /* 0x0 */ u32 model;     /* Model: a part id of the model */
    /* 0x4 */ float rotSpdX; /* RotDegSpdX */
    /* 0x8 */ float rotSpdY; /* RotDegSpdY */
    /* 0xC */ float rotSpdZ; /* RotDegSpdZ */
};
CHECK_SIZEOF(SpaceGadgetParams, 0x10);

/* Class name from RTTI; member names and method names marked "(name inferred)" are not original. */
class SpaceGadget : public Gadget {
  public:
    /* m_state values (names inferred from UpdateBody and OnDamage). */
    enum State { STATE_INTACT = 0, STATE_BREAKING = 1 };

    SpaceGadget(Task *parent, SetAdapter *owner);
    virtual ~SpaceGadget();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests SPACEGADGET.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Reads position, rotation and parameters from the owner and resets the health and the state
     * (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Passes the part id m_params.model to CreateModel, attaches the character info to that part
     * and, when the model has the entry m_params.model + 1000, registers OnDamage with the part's
     * attack object (name inferred). */
    void SetupModel();
    /* Places the model at the character info's position and rotation (name inferred). */
    void UpdateModelMatrix();
    /* Lowers the health by the attack's damage; once it is used up, passes the attacker to AddScore
     * with SCORE_STAGE_BREAK_OBJ and sets m_state to STATE_BREAKING (name inferred). */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* 0x30 */ SpaceGadgetParams m_params;
    /* 0x40 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x48 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* The names of the members below are inferred. */
    /* 0x50 */ State m_state; /* STATE_BREAKING once health is used up, otherwise STATE_INTACT */
    /* 0x54 */ float m_health;
};
CHECK_SIZEOF(SpaceGadget, 0x58);

#endif
