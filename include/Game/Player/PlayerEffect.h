#ifndef GAME_PLAYER_PLAYEREFFECT_H
#define GAME_PLAYER_PLAYEREFFECT_H

#include "Game/Common/ItemKind.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/System/Singleton.h"
#include "Game/System/Task.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Effect {
namespace System {
class EffectElement;
}
} // namespace Effect

namespace Player {

class PlayerBase;
/* The object that does Player::Effect's work, defined in PlayerEffect.cpp (name inferred
 * from the <class>Impl pattern of Boss::Camera::LamborghiniImpl, an RTTI name). */
class EffectImpl;

/* Player::Effect (class name from RTTI; base Task): a character's effect task. A virtual function
 * of Player::PlayerShadow (USA (GUPE8P) 0x800AD3F8) creates it. It registers itself in its player's
 * m_effect and owns an EffectImpl, which does most of its work. The names of its functions are
 * inferred from their bodies and callers, except StopElectric. */
class Effect : public Task {
  public:
    /* What StartCameraDemo can show (names inferred). */
    enum CameraDemoType { CAMERA_DEMO_CHAOS_BLAST = 0, CAMERA_DEMO_CHAOS_CONTROL = 1 };

    Effect(Task *parent, const boost::shared_ptr<PlayerBase> &player);
    virtual ~Effect();
    /* Calls UpdateLight on the player's motion task, when there is one. */
    virtual void Update(float dt);

    /* Starts the camera work of Chaos Blast or Chaos Control and returns its task. type is a
     * CameraDemoType. */
    Task *StartCameraDemo(int type);
    /* Start and stop the belt that follows the player in the character's colour (Test::EffBelt).
     * width is its radius. StartBelt does nothing while there is a belt. */
    void StartBelt(float width);
    void StopBelt();
    /* Start and stop the jets at the player's feet, which fade in and out: the air jet of an air
     * attack, which has a sound, and the run jet of a run with a speed of 100.0f or more, which has
     * none. */
    void StartAirJet();
    void StopAirJet();
    void StartRunJet();
    void StopRunJet();
    /* Start and end the grind effect, which plays the sound of grinding. SetGrindPlaying stops and
     * starts the sound in between. */
    void StartGrind();
    void StopGrind();
    void SetGrindPlaying(bool playing);
    /* Start the awakening of the dark or the hero gauge. One that is running ends first. */
    void StartDarkAwake();
    void StartHeroAwake();
    /* Start and end the task Player::Shadow::Super. StartSuper does nothing while there is one. */
    void StartSuper();
    void StopSuper();
    /* StartElectric starts the task Player::Shadow::Electric unless there is one, and counts its
     * calls. StopElectric takes back one call and ends the task when no call is left. The North
     * American Xbox release prints "Too Much StopElectric" when there was none to take back
     * (0x8D110; name inferred from that text). */
    void StartElectric();
    void StopElectric();
    /* Start and stop the screen's blur and the effect of Chaos Control. StopChaosControl also stops
     * PLAYER_JINGLE_CHAOS_CONTROL, which ChaosControl::Initialize starts. */
    void StartChaosControl();
    void StopChaosControl();
    /* Start and end the slow motion of the status bit Slow. */
    void StartSlow();
    void StopSlow();
    /* Plays the sound and the effect of a step on the ground under the player, unless the player is
     * in the air or hidden. The attribute is that of the motion: MOTION_ATTRIBUTE_STEP and
     * MOTION_ATTRIBUTE_LANDING play the sound of the ground, MOTION_ATTRIBUTE_SKATING_STEP plays
     * SE_SD01_SKATING. */
    void PlayStepEffect(int attribute);
    /* Creates the contact effect of a kind of ground, if it has one. */
    void CreateContactEffect(int kind, const Vector3 *position, const Vector3 *normal);
    /* Shows the effect at the left hand (0), the right hand (1) or the right foot (2) for this
     * frame. index is the payload of MOTION_EVENT_DISPLAY_WINDOW. */
    void ShowRangeEffect(const int *index);
    /* Gives an item to the player's barrier task, if it is one of the three barriers or
     * ITEM_UNBEATEN (Barrier::HandleItem). */
    void StartItemEffect(ItemKind item);
    /* Take the player's barrier away. ClearBarrier lets its effect run out. */
    void ClearBarrier();
    void ClearBarrierImmediate();

    /* Each of the next functions creates effect id of the common effects and returns it. The
     * pointer is empty when no effect was created. The names follow the methods of
     * Effect::PJS::Launcher (EffectLauncher.h). The time scale is that of the player's
     * m_frameTime. CameraDemo multiplies its time step by it too. */

    /* The effect follows the matrix of a node of the player's motion. */
    boost::weak_ptr< ::Effect::System::EffectElement>
    LaunchEffectFollowingNode(PlayerMotion::Node node, int id);
    /* The effect follows matrix. */
    boost::weak_ptr< ::Effect::System::EffectElement>
    LaunchEffectFollowingMatrix(const Matrix34 *matrix, int id);
    /* At position, turned by the angles of the opposite of direction. position must not be null
     * (unchecked). */
    boost::weak_ptr< ::Effect::System::EffectElement>
    LaunchEffectAtDirection(const Vector3 *position, const Vector3 *direction, int id);
    /* At position, turned by the x and y angles of rotation (its z is not used). */
    boost::weak_ptr< ::Effect::System::EffectElement>
    LaunchEffectAtRotation(const Vector3 *position, const Angle3 *rotation, int id);
    /* The effect has no place yet. */
    boost::weak_ptr< ::Effect::System::EffectElement> LaunchEffect(int id);

    /* 0x28 */ boost::scoped_ptr<EffectImpl> m_impl;
};
CHECK_SIZEOF(Effect, 0x30);

} // namespace Player

/* The record at 0x244 of a Player::PlayerBase (placeholder name). Its destructor (USA (GUPE8P)
 * 0x800A25E0) is the only function of it in the game: no code creates the object, and only
 * PlayerBase's destructor destroys it. The member at 0x10 is the only one the destructor
 * destroys; the bytes before it are not mapped. */
class UnkObject_80079BA4 {
  public:
    ~UnkObject_80079BA4();

    /* 0x00 */ u8 field_0x0[0x10];
    /* 0x10 */ boost::scoped_ptr<class UnkObject_800A267C> field_0x10;
};
/* Checks only the recovered view: nothing creates the object, so its size is not known. */
CHECK_SIZEOF(UnkObject_80079BA4, 0x14);

/* The object that UnkObject_80079BA4's member at 0x10 owns (placeholder name; its layout is not
 * mapped). Its destructor is inline and does nothing: the copy of boost::checked_delete for it
 * (0x800A267C) tests the pointer before freeing it. */
class UnkObject_800A267C {
  public:
    ~UnkObject_800A267C() {}
};

/* An 8-byte object whose constructor (0x800A26E0) clears both words and whose destructor
 * (0x800A26A4) does nothing (placeholder name). The only call of its accessor (0x801E5BD0) is in
 * CreateSingletons (0x801E5B18). The accessor's pointer is in the .sbss of NpcControlSonicType.cpp
 * (0x805EE310), which does not use the object, so the class derives from the template
 * (Singleton.h). USA (GUPE8P) addresses. */
class UnkObject_800A26E0 : public Sonicteam::System::Singleton<UnkObject_800A26E0> {
  public:
    UnkObject_800A26E0();
    ~UnkObject_800A26E0();

    /* 0x0 */ u32 field_0x0;
    /* 0x4 */ u32 field_0x4;
};
CHECK_SIZEOF(UnkObject_800A26E0, 0x8);

/* The effects and the sound of one kind of ground (names inferred): the effect and the sound of a
 * step, the effect that follows the feet in a fast run, and the effect where the player hits it.
 * The effects are ids, as is the sound; -1 means none. */
struct GroundEffect {
    /* 0x0 */ s32 stepEffect;
    /* 0x4 */ s32 footmarkEffect;
    /* 0x8 */ s32 contactEffect;
    /* 0xC */ s32 stepSound;
};
CHECK_SIZEOF(GroundEffect, 0x10);

/* Replace the player's effects for a kind of ground (GroundRecord::kind) and restore the default
 * ones (names inferred). kind is not checked. */
void SetPlayerGroundEffect(int kind, s32 stepEffect, s32 footmarkEffect, s32 contactEffect,
                           s32 stepSound);
void ResetPlayerGroundEffect(int kind);

#endif
