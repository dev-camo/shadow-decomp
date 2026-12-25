#ifndef GAME_BREAKABLEORNAMENT_H
#define GAME_BREAKABLEORNAMENT_H

#include "Game/CharaColliAttack.h"
#include "Game/Gadget.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/AudioLoopHandle.h"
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
 * with that id, the constructor calls Gadget::MarkError and Gadget::Deactivate, sets Task flag 0x01
 * and returns before it creates the model or installs the callback. The constructor installs the
 * attack callback only when attaching the character info (EnableCollisionSetting) returns true and
 * the attack object still exists. While it is intact (state 1), an attack whose attack object has
 * expired or has bit 1 of its word at 0x40 set is rejected; any other attack subtracts its damage
 * from the health. When the health is then <= 0 (a NaN health is not), the attack switches to state
 * 2 and passes the attack object's owner (its character info) to AddScore with
 * SCORE_STAGE_BREAK_OBJ when that owner still exists. The next UpdateBody then attempts the crash
 * effect (StartCrashEffect), drops the part target, stops the sound and attempts to switch to the
 * wreck model (ShowBrokenModel), or finishes (Gadget::Deactivate, Task flag 0x01) when there is
 * none (behaviour inferred). Method and member names and the parameters' pointer and reference
 * spellings are inferred. */
class BreakableOrnament : public Gadget {
  public:
    BreakableOrnament(Task *parent, SetAdapter *owner, const char *fileName);
    virtual ~BreakableOrnament();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);
    /* Finished (Task flag 0x01 set, true returned) when Gadget::MustFinish reports it. Otherwise,
     * while m_stateFlags bit 3 is clear, it asks Gadget::IsOutOfRange; when that reports, it sets
     * bit 3, calls the model's fn_8015FC94 with -1 when the model pointer is non-null and returns
     * false. Once bit 3 is set, it finishes when the model pointer is non-null and the model's
     * fn_8015FBF8 returns true (name inferred). */
    virtual bool IsFinished();

    /* Copies the owner's position and its rotation (converted to radians), and the model parameter
     * only when the owner's parameter size is 4 (SetAdapter::GetParams; otherwise m_modelIndex
     * keeps its value); returns to state 0, sets m_stateFlags bits 1 and 2 from the owner (see
     * m_stateFlags) and clears bit 3 (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* When the model pointer is non-null, places the model at the character info, turned by the
     * character info's rotation about the y, x and z axes in that order (name inferred). */
    void UpdateModelMatrix();
    /* The model attack object's callback (name inferred; behaviour in the class comment). It
     * reports 3 when the health is <= 0 after the subtraction; otherwise 1 when the attack's damage
     * is > 0.9 (the model's fn_8016268C then gets 0.25 when the model pointer is non-null), and 5
     * when it is not (also for a NaN damage). A NaN health takes the damage test. Outside state 1,
     * and for a rejected attack, it reports 5 and leaves the health unchanged. */
    void OnAttack(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Returns at once when CurrentStage::IsTimeSlowed is true and CurrentStage::IsSlowMotionActive
     * false. Otherwise starts the crash effect (fn_8015D93C) with the clump of the crash part (with
     * m_stateFlags bit 1 set, its parameters also get the character info's height at 0x40 and 1 at
     * 0x4A) and plays the crash sound, both at the ornament's position plus the offset in their
     * record (name inferred). */
    void StartCrashEffect();
    /* Returns false, without a change, when there is no wreck model. Otherwise switches to it. When
     * the data has a motion with its name, starts it (fn_801609F8), with the wreck's collision
     * following it, and enters state 3; otherwise enters state 4, with the collision when the crash
     * info names one. The results of CreateModel, EnableCollisionSetting and fn_801609F8 are
     * ignored. Then creates a new part target for the parts of the model (fn_80166AF4,
     * fn_80169D00), starts the loop of the sound with the wreck model's name when there is one and
     * returns true (name inferred). */
    bool ShowBrokenModel();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_target;
    /* 0x48 */ GadgetBuilder::GadgetData *m_gadgetData; /* the data of the model's file */
    /* 0x4C */ boost::shared_ptr<GadgetBuilder::CrashInfoCtrl> m_crashInfo;
    /* 0x54 */ s32 m_modelIndex; /* the "model" parameter */
    /* 0 after ReadOwner, 1 intact, 2 to break at the next update, 3 playing the broken entry's
     * motion, 4 broken (inferred). */
    /* 0x58 */ s32 m_state;
    /* The model parameter m_crashInfo was loaded for (inferred from the same member of BreakWall,
     * SecurityLaser and PopFooting, which compare it with the model parameter on reset); this class
     * only writes it. */
    /* 0x5C */ s32 m_loadedModelIndex;
    /* 0x60 */ float m_health;
    /* 0x64 */ AudioLoopHandle m_sound;
    /* Bit 0 is set or cleared only by the constructor, from whether the model has a motion of the
     * entry's name (SetupMotion); ResetFromOwner's reload and ShowBrokenModel leave it unchanged,
     * and state 1 reads it. Every ReadOwner (constructor and reset) sets or clears bit 1 from
     * FLAG_TYPE_SPECIFIC of the owner's initial flags (SetAdapter::GetInitialFlags) and bit 2 from
     * whether the owner's com id is above 0. While bit 2 is set, UpdateBody reads the switch of
     * that id (SwitchManager): when it is on and the model's fn_801626F4 is false, it calls the
     * model's fn_80162790 and, when there is a part target, its fn_80166C70; when it is off and
     * fn_801626F4 is true, fn_8016271C and (with a part target) fn_80166B70. The model pointer is
     * not checked there. Bit 3 is set by IsFinished when Gadget::IsOutOfRange reports and cleared
     * by ReadOwner. */
    /* 0x80 */ UnkBitFlags_80014E04 m_stateFlags;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(BreakableOrnament, 0x88);

} // namespace ArtWork

#endif
