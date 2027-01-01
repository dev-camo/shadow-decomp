#ifndef GAME_GADGET_COMMON_ARTWORKBREAKABLEORNAMENT_H
#define GAME_GADGET_COMMON_ARTWORKBREAKABLEORNAMENT_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/Gadget.h"
#include "Game/System/BitSet.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class GadgetCharInfo;
class GadgetModelInfo;
namespace GadgetBuilder {
class CrashInfoCtrl;
struct GadgetData;
} // namespace GadgetBuilder
namespace GadgetParticle {
class GadgetParticleCtrl;
}

namespace ArtWork {

/* ArtWork::BreakableOrnament (class name from RTTI; the "ART GADGET" and "ART GADGET ZONE" gadgets,
 * with the model files ARTISTGADGET.BIN and ARTGADGETZONE.BIN): an ornament that shows the model
 * named by the crash info with the id of its "model" parameter (the result of CreateModel is
 * ignored) and starts with the health that the crash info gives. When the file has no crash info
 * with that id, the constructor calls Gadget::MarkError and Gadget::Deactivate, finishes the task
 * and returns before it creates the model or installs OnDamage. The constructor installs that
 * damage callback only when attaching the character info (EnableCollisionSetting) returns true and
 * the attack object still exists. While it is intact (STATE_INTACT), a jump, or an attack whose
 * attack object has expired, is blocked; any other attack subtracts its damage from the health.
 * When the health is then <= 0 (a NaN health is not), the attack enters STATE_BREAKING and passes
 * the attack object's owner (its character info) to AddScore with SCORE_STAGE_BREAK_OBJ when that
 * owner still exists. The next UpdateBody then attempts the crash effect (StartCrashEffect), drops
 * the particle control, stops the sound and attempts to switch to the wreck model
 * (ShowBrokenModel), or finishes (Gadget::Deactivate and Finish) when there is none (behaviour
 * inferred). Method and member names and the parameters' pointer and reference spellings are
 * inferred. */
class BreakableOrnament : public Gadget {
  public:
    /* The values of m_state (names inferred). */
    enum State {
        STATE_START = 0, /* after ReadOwner, until the next update */
        STATE_INTACT = 1,
        STATE_BREAKING = 2,     /* the next update breaks the ornament */
        STATE_WRECK_MOTION = 3, /* plays the motion of the wreck model */
        STATE_BROKEN = 4
    };

    /* The bits of m_stateFlags (names inferred). */
    enum Flag {
        /* The model has a motion with its name. Only the constructor sets or clears it. */
        FLAG_HAS_MOTION = 0,
        FLAG_PIECES_BOUNCE = 1, /* FLAG_TYPE_SPECIFIC of the owner's initial flags */
        /* The owner has a com id above 0: the ornament is hidden while the switch of that id is on
         * (SwitchManager). */
        FLAG_HAS_SWITCH = 2,
        FLAG_FADING_OUT = 3 /* out of range: see IsFinished */
    };

    BreakableOrnament(Task *parent, SetAdapter *owner, const char *fileName);
    virtual ~BreakableOrnament();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);
    /* Finishes the task and returns true when Gadget::MustFinish returns true. Otherwise, while
     * FLAG_FADING_OUT is clear, it asks Gadget::IsOutOfRange; when that reports, it sets the flag,
     * calls the model's FadeOut with -1 when the model pointer is non-null and returns false. Once
     * the flag is set, it finishes when the model pointer is non-null and the model's IsFadedOut
     * returns true (name inferred). */
    virtual bool IsFinished();

    /* Create the gadget under the Gadget root for the "ART GADGET" and "ART GADGET ZONE"
     * descriptors (names inferred). */
    static void Create(SetAdapter *owner);
    static void CreateZone(SetAdapter *owner);
    /* Request ARTISTGADGET.BIN and ARTGADGETZONE.BIN (names inferred). */
    static void Initialize();
    static void InitializeZone();
    /* The descriptors' unload hooks; do nothing (names inferred). */
    static void Finalize();
    static void FinalizeZone();

    /* Copies the owner's position and its rotation (converted to radians), and the model parameter
     * only when the owner's parameter size is 4 (SetAdapter::GetParams; otherwise m_modelIndex
     * keeps its value); returns to STATE_START, sets or clears FLAG_PIECES_BOUNCE and
     * FLAG_HAS_SWITCH and clears FLAG_FADING_OUT (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* When the model pointer is non-null, places the model at the character info, turned by the
     * character info's rotation about the y, x and z axes in that order (name inferred). */
    void UpdateModelMatrix();
    /* The model attack object's callback (name inferred; behaviour in the class comment). The
     * result is ATTACK_RESULT_DESTROYED when the health is <= 0 after the subtraction; otherwise
     * ATTACK_RESULT_DAMAGED when the attack's damage is > 0.9 (the model's StartBlink then gets
     * 0.25 when the model pointer is non-null), and ATTACK_RESULT_BLOCKED when it is not (also for
     * a NaN damage). A NaN health takes the damage test. Outside STATE_INTACT every attack is
     * blocked and leaves the health unchanged. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Returns at once when CurrentStage::IsTimeSlowed is true and CurrentStage::IsSlowMotionActive
     * false. Otherwise starts the crash effect (SetEffectCrash3D_R) with the clump of the crash
     * part (with FLAG_PIECES_BOUNCE set, the pieces bounce at the character info's height) and
     * plays the crash sound, both at the ornament's position plus the offset in their record (name
     * inferred). */
    void StartCrashEffect();
    /* Returns false, without a change, when there is no wreck model. Otherwise switches to it. When
     * the data has a motion with its name, starts it (GadgetModelInfo::RequestMotion), with the
     * wreck's collision following it, and enters STATE_WRECK_MOTION; otherwise enters STATE_BROKEN,
     * with the collision when the crash info names one. The results of CreateModel,
     * EnableCollisionSetting and RequestMotion are ignored. Then creates a new particle control for
     * the parts of the model (CreateGadgetParticleCtrl, GadgetUtility::AddPartToParticleCtrl),
     * starts the loop of the sound with the wreck model's name when there is one and returns true
     * (name inferred). */
    bool ShowBrokenModel();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x48 */ GadgetBuilder::GadgetData *m_gadgetData; /* the data of the model's file */
    /* 0x4C */ boost::shared_ptr<GadgetBuilder::CrashInfoCtrl> m_crashInfo;
    /* 0x54 */ s32 m_modelIndex; /* the "model" parameter */
    /* 0x58 */ State m_state;
    /* The model parameter m_crashInfo was loaded for (inferred from the same member of BreakWall,
     * SecurityLaser and PopFooting, which compare it with the model parameter on reset); this class
     * only writes it. */
    /* 0x5C */ s32 m_loadedModelIndex;
    /* 0x60 */ float m_health;
    /* 0x64 */ AudioLoopHandle m_sound;
    /* 0x80 */ BitSet32 m_stateFlags; /* Flag bits */
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF_GC(BreakableOrnament, 0x88);
CHECK_SIZEOF_PS2(BreakableOrnament, 0xB0);

} // namespace ArtWork

#endif
