#ifndef GAME_GADGET_CITY_FALLROAD_H
#define GAME_GADGET_CITY_FALLROAD_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* FallRoad (class name from RTTI): the gadget type FALL_LARGE. Member and method names are
 * inferred (the virtual methods use Gadget's inferred names). */
class FallRoad : public Gadget {
  public:
    /* State values (names inferred from UpdateBody and CT0202FALLROAD00_ANIM.MTN). */
    enum State {
        STATE_WAIT = 0,
        /* Plays motion 0 (shakes the road before it falls) until motion work flag 3 is set. */
        STATE_SHAKING = 1,
        STATE_FALLING = 2,
        STATE_LANDED = 3
    };

    FallRoad(Task *parent, SetAdapter *owner);
    virtual ~FallRoad();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests FALLROAD.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Allocates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position and rotation (keeping only the rotation about the y axis), the
     * height parameter and the com id (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the falling position, turned about the y axis and raised by the bounce
     * offset (name inferred). */
    void UpdateModelMatrix();

    static const char *s_name;

    /* 0x30 */ float m_height; /* the parameter "Height": how far above the owner the road starts */
    /* 0x34 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x3C */ GadgetModelInfo *m_model;
    /* 0x40 */ State m_state;
    /* 0x44 */ u8 m_comId;         /* the owner's com id (SetAdapter::GetComId) */
    /* 0x48 */ Vector3 m_position; /* the falling position */
    /* 0x54 */ Vector3 m_velocity;
    /* 0x60 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0x68 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl>
        m_particleCtrl;            /* created on landing */
    /* 0x70 */ float m_bounce;     /* the model's vertical offset after landing */
    /* 0x74 */ float m_prevBounce; /* m_bounce of the previous frame */
};
CHECK_SIZEOF_GC(FallRoad, 0x78);
CHECK_SIZEOF_PS2(FallRoad, 0x90);

#endif
