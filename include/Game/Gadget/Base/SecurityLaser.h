#ifndef GAME_GADGET_BASE_SECURITYLASER_H
#define GAME_GADGET_BASE_SECURITYLASER_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/System/BitSet.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rwcore.h"
#include "layout_check.h"

namespace SecurityLaser {

/* SecurityLaser::SetSecurityLaser (class name from RTTI; the gadget's descriptor is "SECURITY
 * LASER"): a laser that shows three entries of SECURITYLASER.BIN, the base (the "model" parameter),
 * the beam (entry 2) and the beam's end (entry 3). The beam starts at frame 1 of the base and points
 * along the gadget's rotation, turned about the y axis by a swing angle. The gadget moves back and
 * forth between its position plus and minus the "X", "Y", "Z" offset (a sine with the period
 * "move sec") and swings by up to half of "rot Y(deg)" either way (a cosine with the period "rot
 * time(sec)"). An attack object follows the beam. Type "Normal" shortens the beam at an
 * object along it; types "Normal" and "Fixed w/Eff" show an effect at the beam's end and play the
 * base model's loop sound there (behaviour inferred). Member names and the names of the
 * non-virtual methods are inferred from the code. */
class SetSecurityLaser : public Gadget {
  public:
    /* m_type parameter values (names from s_typeLabels). */
    enum Type { TYPE_NORMAL = 0, TYPE_FIXED = 1, TYPE_FIXED_WITH_EFFECT = 2 };

    /* m_flags bits (names inferred from ReadOwner, UpdateModelMatrices and UpdateBeam). */
    enum Flag {
        /* Set for TYPE_NORMAL: UpdateBeam probes for an object along the beam and shortens it. */
        FLAG_CHECK_COLLISION = 0,
        /* Set for TYPE_NORMAL and TYPE_FIXED_WITH_EFFECT: enables the end effect and loop sound. */
        FLAG_EFFECT_AND_SOUND = 1
    };

    SetSecurityLaser(Task *parent, SetAdapter *owner);
    virtual ~SetSecurityLaser();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests SECURITYLASER.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Reads the position, rotation and parameters from the owner, restarts the movement and the
     * swing from the read position, forgets the beam's frame and sets the flags for the type (name
     * inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the base at the character info and updates the beam; once the beam's frame is known,
     * places the beam model, scaled to the beam's length, and the end model, and plays the loop
     * sound at the beam's end while FLAG_EFFECT_AND_SOUND is set. Until then it looks the frame up
     * (name inferred). */
    void UpdateModelMatrices();
    /* Advances the movement and the swing by dt (name inferred). */
    void UpdateMotion(float dt);
    /* Sets the beam's segment from the frame along the gadget's rotation and the swing angle, cuts
     * it at the object that FindNearestHit finds while FLAG_CHECK_COLLISION is set, passes it to
     * the attack object (Weapon::Bullet::TestHit) and moves the effect to the beam's end (name
     * inferred). */
    void UpdateBeam();
    /* Keeps the sound with the name of the base model and "_lp" behind it (name inferred). */
    void FindLoopSound();
    /* The two callbacks that Weapon::Bullet::CreateAttack gives the attack object. Both are empty
     * (names inferred). */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetModelInfo> m_beamModel;
    /* 0x48 */ boost::shared_ptr<GadgetModelInfo> m_endModel;
    /* 0x50 */ GadgetBuilder::GadgetData *m_gadgetData; /* the data of the model's file */
    /* The parameter block, which SetAdapter::GetParams reads from the owner: the entries of the
     * descriptor's table in order (names from the table's strings; the effects are inferred from
     * the code). */
    /* 0x54 */ s32 m_modelIndex; /* "model": the model entry of the base */
    /* 0x58 */ float m_length;   /* "length": the length of the beam */
    /* 0x5C */ float m_rotTime;  /* "rot time(sec)": the period of the swing */
    /* 0x60 */ float m_rotY;     /* "rot Y(deg)": the full angle of the swing about the y axis */
    /* 0x64 */ float m_moveTime; /* "move sec": the period of the movement */
    /* "X", "Y" and "Z": the offset of the movement's turning points from the position read. */
    /* 0x68 */ float m_moveX;
    /* 0x6C */ float m_moveY;
    /* 0x70 */ float m_moveZ;
    /* 0x74 */ s32 m_type;             /* "type": a Type value */
    /* 0x78 */ s32 m_loadedModelIndex; /* the model entry the base was set up with */
    /* 0x7C */ float m_moveTimer;
    /* 0x80 */ float m_moveSpeed;      /* degrees of the movement's cycle per second */
    /* 0x84 */ Vector3 m_basePosition; /* the position read from the owner */
    /* The collision object of the base's model entry (GadgetModelInfo::GetCollision), which the
     * beam's probe skips. */
    /* 0x90 */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0x98 */ RwFrame *m_beamFrame; /* frame 1 of the base, the start of the beam */
    /* 0x9C */ float m_rotTimer;
    /* 0xA0 */ float m_rotSpeed; /* degrees of the swing's cycle per second */
    /* 0xA4 */ float m_angle;    /* the swing angle about the y axis, in radians */
    /* 0xA8 */ float m_beamLength;
    /* 0xAC */ u16 m_loopSoundId; /* -1 (0xFFFF) when there is none */
    /* 0xB0 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attack;
    /* 0xB8 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0xC0 */ BitSet32 m_flags; /* Flag bits (hides Task::m_flags) */
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF_GC(SetSecurityLaser, 0xC8);
CHECK_SIZEOF_PS2(SetSecurityLaser, 0xE0);

} // namespace SecurityLaser

#endif
