#ifndef GAME_GADGET_COMMON_SETPARTICLE_H
#define GAME_GADGET_COMMON_SETPARTICLE_H

#include "Game/Effect/EffectElement.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

/* The gadget parameters in the order of the descriptor's table (names from the table's strings).
 * The constructor stores the defaults the gadget starts with. */
struct SetParticleParams {
    SetParticleParams() : number(0), scaleX(1.0f), scaleY(1.0f), scaleZ(1.0f) {}

    /* 0x00 */ s32 number; /* the effect id passed to PlayStageEffect */
    /* 0x04 */ float scaleX;
    /* 0x08 */ float scaleY;
    /* 0x0C */ float scaleZ;
};
CHECK_SIZEOF(SetParticleParams, 0x10);

/* SetParticle (class name from RTTI; the gadget's descriptor is "PARTICLE"): an effect without a
 * model. The constructor starts effect "number" at the character info's position with the direction
 * (0, 1, 0) (PlayStageEffect); when the effect's weak pointer is not expired and the effect still
 * locks, it stores the address of m_matrix as the effect's matrix source (SetMatrixSource).
 * m_matrix holds the owner's position, rotation and scale. A reset with another "number" first
 * clears the old effect's ELEMENT_ACTIVE flag, when its weak pointer is not expired and it still
 * locks, and resets the weak pointer (only when it was not expired), then starts the new effect the
 * same way. The destructor clears the flag and resets the pointer under the same conditions. The
 * update does nothing. Behaviour inferred; method names marked "(name inferred)" are not
 * original. */
class SetParticle : public Gadget {
  public:
    SetParticle(Task *parent, SetAdapter *owner);
    virtual ~SetParticle();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* The descriptor's load hook; does nothing (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position and rotation into the character info and the parameters when the
     * owner's parameter block has their size (SetAdapter::GetParams), then builds m_matrix from the
     * position, the rotations about y, x and z and the scale (name inferred). */
    void CopyFromOwner(SetAdapter *owner);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ SetParticleParams m_params;
    /* 0x48 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x50 */ Matrix34 m_matrix; /* stored as the effect's matrix source */
};
CHECK_SIZEOF_GC(SetParticle, 0x80);
CHECK_SIZEOF_PS2(SetParticle, 0x90);

#endif
