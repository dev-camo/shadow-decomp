#ifndef GAME_GADGET_CITY_GUNBUILDING_H
#define GAME_GADGET_CITY_GUNBUILDING_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/Target.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* GunBuilding (class name from RTTI): the gadget type GUN_BUILDING. Member and method names are
 * inferred (the virtual methods use Gadget's inferred names). */
class GunBuilding : public Gadget {
  public:
    /* State values (names inferred from UpdateBody and OnDamage). */
    enum State {
        STATE_INTACT = 0,
        /* Health reached zero in OnDamage; next update shows the break effect and swaps to the
         * ruined model. */
        STATE_BREAKING = 1,
        STATE_BROKEN = 2
    };

    GunBuilding(Task *parent, SetAdapter *owner);
    virtual ~GunBuilding();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests GUNBUILDING.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Allocates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position and rotation (keeping only the rotation about the y axis) and the
     * com id (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info's position, turned about the y axis (name
     * inferred). */
    void UpdateModelMatrix();
    /* The collision object's damage callback (name inferred). */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Shows the break effect with the file of the model's entry 2 (name inferred). */
    void ShowBreakEffect();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* Owned. The destructor, UpdateModelMatrix, ResetFromOwner, ShowBreakEffect and the start of
     * UpdateBody test it for null; the constructor and the break in UpdateBody assume the
     * allocation succeeded. */
    /* 0x38 */ GadgetModelInfo *m_model;
    /* 0x3C */ State m_state;
    /* 0x40 */ u8 m_comId; /* the owner's com id (SetAdapter::GetComId) */
    /* 0x44 */ float m_health;
    /* 0x48 */ float m_hitDelay; /* the time left before the next hit counts */
    /* 0x4C */ boost::shared_ptr<Target> m_target;
    /* 0x54 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment (0x58 bytes in the PS2
 * release (SLUS-21261), allocation at 0x636C48). */
CHECK_SIZEOF_GC(GunBuilding, 0x60);
CHECK_SIZEOF_PS2(GunBuilding, 0x58);

#endif
