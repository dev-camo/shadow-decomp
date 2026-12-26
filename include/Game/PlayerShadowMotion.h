#ifndef GAME_PLAYERSHADOWMOTION_H
#define GAME_PLAYERSHADOWMOTION_H

#include "Game/Callback.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerMotionEventArgs.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include <vector>
#include "layout_check.h"

class MotionBinding;
struct _stMtnCallbackParam;

namespace Player {
class PlayerBase;

namespace Shadow {

class MotionHand;
class MotionEye;
class MotionSub;

/* A file in an archive: the key of the archive and the number of the file, as the functions of
 * ResourceManager take them. -1 stands for no file. (Names inferred.) */
struct ResourceFile {
    ResourceFile() : resourceKey(-1), index(-1) {}
    ResourceFile(int key, int file) : resourceKey(key), index(file) {}

    /* 0x0 */ int resourceKey;
    /* 0x4 */ int index;
};
CHECK_SIZEOF(ResourceFile, 0x8);

/* The models of the hands (names inferred, after the files). GUN, SWORD and BAR are left hands with
 * the grip for such a thing. */
enum HandModel {
    HAND_MODEL_LEFT,
    HAND_MODEL_RIGHT,
    HAND_MODEL_GUN,
    HAND_MODEL_SWORD,
    HAND_MODEL_BAR,
    HAND_MODEL_MAX
};

/* The files that ShadowMotion, MotionHand and MotionEye need (names inferred). PlayerShadow fills
 * in those of its character. */
struct MotionResources {
    enum { EYE_MAX = 2, EYELID_FRAME_MAX = 5 };

    /* 0x00 */ ResourceFile body;
    /* 0x08 */ ResourceFile hands[HAND_MODEL_MAX];
    /* The frames of the eyelids from open to closed. The first one has no file. */
    /* 0x30 */ ResourceFile eyelids[EYELID_FRAME_MAX];
    /* 0x58 */ ResourceFile eyes[EYE_MAX]; /* left, right */
    /* 0x68 */ ResourceFile motions;       /* of the body and the hands */
    /* 0x70 */ ResourceFile bones;         /* of the body */
};
CHECK_SIZEOF(MotionResources, 0x78);

/* A target for a limb (name inferred). As long as it is set, the callbacks of the limb's nodes bend
 * the limb so that its hand or foot reaches it. An arm that has a weight but no target points to
 * where the player aims. */
class IKTarget {
  public:
    IKTarget();
    ~IKTarget();

    /* 0x00 */ Matrix34 m_joints[3]; /* what the nodes get; a leg has two of them */
    /* The target is a fixed matrix, or the position that the callback gives if there is one. */
    /* 0x90 */ Matrix34 m_matrix;
    /* 0xC0 */ CallbackHolder<void, IKEventArgs &> m_callback;
    /* 0xCC */ bool m_isSet;
    /* 0xD0 */ float m_weight; /* of an arm, 0 (the motion alone) to 1 */
};
CHECK_SIZEOF(IKTarget, 0xD4);

/* The rotation that the head has in addition to that of the motion (name inferred). */
class HeadRotation {
  public:
    HeadRotation();

    /* For the callback of the node of the head. Turns the head some of the way to the player's
     * target, or back when there is none or the head is not to turn to it
     * (PlayerMotion::SetLookAtTarget). */
    void Update(_stMtnCallbackParam *data, float dt);

    /* 0x0 */ Quat m_rotation;
};
CHECK_SIZEOF(HeadRotation, 0x10);

/* Player::Shadow::ShadowMotion (class name and base from RTTI): the motion of Shadow, and of the
 * characters of the two-player game, who share his motion file. It has the model of the body. The
 * hands, the eyes and the additional models of some characters belong to tasks below it. The names
 * of the functions and members are inferred. */
class ShadowMotion : public PlayerMotion {
  public:
    typedef void (ShadowMotion::*StateFunction)();

    ShadowMotion(Task *parent, const boost::shared_ptr<PlayerBase> &owner,
                 const MotionResources &resources);
    virtual ~ShadowMotion();
    virtual void Update(float dt);
    virtual void SetMotion(State state, float blendFrames);
    virtual void CollectClumps(std::vector<void *> &objects);
    virtual void SelectHandPair(int pair);
    virtual void SetExternalMotion(const UnkModelCommand_804CD558 &motion, float blendFrames);
    virtual void ClearIKTarget(Limb limb);
    virtual void SetIKTarget(Limb limb, const Matrix34 &target);
    virtual void SetIKTarget(Limb limb, const IKEventCallback &callback);
    virtual void SetIKWeight(Limb limb, float weight);
    virtual float GetIKWeight(Limb limb);
    virtual void GetHandPlayWorks(_stMtnPlayWork *&left, _stMtnPlayWork *&right);
    virtual int GetEyelidFrame();
    virtual void Show();
    virtual void Hide();

    /* Once the character's archive is loaded, makes the model and the tasks below this one, and
     * starts the motion of the state that was set before. */
    void TrySetup();

    /* Make and delete the model and the motion control. */
    void CreateModel();
    void DestroyModel();

    /* Gives the nodes of PlayerMotion::Node their matrices. */
    void SetNodes();

    /* Steps the motion and places the models. */
    void UpdateMotion(float dt);

    /* Shows or hides the models: they are hidden together with the player, and in every second
     * update while the status bit InvincibleForTime is set. */
    void UpdateVisibility();

    /* Lets the right arm reach for the place where the player holds an object. GetHoldTarget is the
     * callback that gives this place. */
    void SetHoldTarget();
    void GetHoldTarget(IKEventArgs &args);

    /* The functions of the states. They run before and after a step of the motion. */
    void PreUpdateDefault();
    void PostUpdateDefault();
    void PreUpdateIdle();
    void PreUpdateSpeedBlend();
    void PreUpdateParallelMove();
    void PreUpdateJump();
    void PreUpdateFall();
    void PreUpdateLanding();
    void PreUpdateDirectionalJump();
    void PreUpdateSpin();
    void PostUpdateSpin();
    void PreUpdateHang();
    void PreUpdateVerticalHang();
    void PreUpdateGrind();
    void PreUpdateRailSwitch();
    void PreUpdateThrow();
    void PreUpdateTurnOver();
    void PreUpdateHomingJump();
    void PreUpdateGrindAttack();
    void PreUpdateAirShot();
    void PreUpdateDamage();
    void PostUpdateDamage();
    void PreUpdateDead();
    void PreUpdateSuper();
    void PreUpdateSuperJumpDash();
    void PreUpdateSuperDamage();

    /* 0x458 */ Mode m_mode;
    /* 0x45C */ MotionBinding *m_motionBinding;
    /* 0x460 */ StateFunction m_preUpdateFn;
    /* 0x46C */ StateFunction m_postUpdateFn;
    /* 0x478 */ float m_deltaTime; /* of this update, for the head */
    /* 0x47C */ HeadRotation m_headRotation;
    /* Whether the motion moves the player. PreUpdateIdle turns that off for its update. */
    /* 0x48C */ bool m_usesRootMotion;
    /* 0x490 */ IKTarget m_ikTargets[4]; /* by Limb */
    /* 0x7E0 */ MotionHand *m_motionHand;
    /* 0x7E4 */ MotionEye *m_motionEye;
    /* 0x7E8 */ MotionSub *m_motionSub; /* null for a character without additional models */
    /* 0x7EC */ MotionResources m_resources;
    /* 0x864 */ u8 field_0x864[4]; /* nothing uses these bytes */
};
CHECK_SIZEOF(ShadowMotion, 0x868);
CHECK_OFFSETOF(ShadowMotion, m_mode, 0x458);
CHECK_OFFSETOF(ShadowMotion, m_preUpdateFn, 0x460);
CHECK_OFFSETOF(ShadowMotion, m_headRotation, 0x47C);
CHECK_OFFSETOF(ShadowMotion, m_ikTargets, 0x490);
CHECK_OFFSETOF(ShadowMotion, m_motionHand, 0x7E0);
CHECK_OFFSETOF(ShadowMotion, m_resources, 0x7EC);

} // namespace Shadow
} // namespace Player

extern "C" {
/* Creates a Player::Shadow::ShadowMotion (placeholder name). Player::PlayerShadow's constructor
 * calls it at 0x800ADAF4 and overwrites r3 at 0x800ADAF8 without using a result. */
void fn_800B10CC(Task *parent, const boost::shared_ptr<Player::PlayerBase> &owner,
                 const Player::Shadow::MotionResources &resources);
}

#endif
