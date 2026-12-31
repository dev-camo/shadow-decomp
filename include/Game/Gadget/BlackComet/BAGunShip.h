#ifndef GAME_GADGET_BLACKCOMET_BAGUNSHIP_H
#define GAME_GADGET_BLACKCOMET_BAGUNSHIP_H

#include "Game/Gadget/Gadget.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/Target.h"
#include "Game/System/BitSet.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Gadget/Common/SetGeneratorManager.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rwcore.h"
#include "layout_check.h"

namespace BAGunShip {

/* The gadget parameters in the order of the descriptor's table (names from the table's labels). */
struct BAGunShipParams {
    BAGunShipParams()
        : radius(0.0f), height(0.0f), second(0.0f), attack(0), field_0x10(0.0f), comId(0), num(0),
          delay(0.0f), interval(0.0f) {}

    /* 0x00 */ float radius;
    /* 0x04 */ float height;
    /* 0x08 */ float second;
    /* 0x0C */ s32 attack;       /* "attack OFF" when 0, "attack ON" otherwise */
    /* 0x10 */ float field_0x10; /* labelled "N/A"; nothing here reads it */
    /* For the SetGenerator::Manager, not the switch the gadget waits for (m_comId). */
    /* 0x14 */ s32 comId;
    /* 0x18 */ s32 num;
    /* 0x1C */ float delay;
    /* 0x20 */ float interval;
};
CHECK_SIZEOF(BAGunShipParams, 0x24);

/* BAGunShip::BAGunShip (class name from RTTI; the gadget's descriptor is "BA GUNSHIP"): a gadget
 * that shows the BAGUNSHIP.BIN model. Once the switch of its com id reports 1 (at once when the com
 * id is not positive) it waits until a player touches its collision object, then starts the
 * descending motion ("dm0000gunship_dn"). When that motion ends it enters STATE_STAY if
 * FLAG_NO_TIME_LIMIT is set ("second" <= 0) and STATE_STAY_TIMED otherwise, with m_timer set to
 * "second", playing the stay motion ("dm0000gunship_st"). Each update in STATE_STAY_TIMED first
 * subtracts the time from m_timer; once m_timer <= 0 it starts the ascending motion
 * ("dm0000gunship_up", STATE_ASCENDING) and skips the shot check in that update (a NaN "second"
 * never ascends). Otherwise in STATE_STAY_TIMED, and on every update in STATE_STAY, when "attack"
 * is set it calls Shoot once the shot timer is <= 0 and restarts the timer at the "interval" that
 * Shoot returns; a shot needs the model's muzzle frame (see Shoot). ReadOwner sets the shot timer
 * to "interval"; in every state the update subtracts the time from it and sets it to 0 only when
 * the result is < 0 (a NaN stays). Some attacks take health from it in STATE_STAY_TIMED and
 * STATE_STAY (see OnDamage). When the ascending motion ends it only sets STATE_GONE and clears
 * FLAG_ENGINE_SOUND; the next UpdateBody calls Gadget::Deactivate and finishes the task. After
 * OnDamage has set STATE_BROKEN, the state switch of UpdateBody calls StartCrashEffect, passes
 * Weapon::Kind::BigBarrel to SpawnScatteringWeapon and the preset 3 to
 * GadgetUtility::StartVibrationWithPos, calls Gadget::Deactivate and finishes the task. It also
 * drives a SetGenerator::Manager built from "ComId", "num" and "delay", rebuilt on every update in
 * STATE_INIT; the calls on it are skipped while its pointer is null. Behaviour inferred; method
 * names marked "(name inferred)" and the parameters' pointer and reference spellings are not
 * original. */
class BAGunShip : public Gadget {
  public:
    /* m_state values (names inferred from what each state does and the motions in
     * DM0000GUNSHIP.MTP: dm0000gunship_dn, dm0000gunship_st, dm0000gunship_up). */
    enum State {
        STATE_INIT,         /* after construction or a reset; waits for com id switch */
        STATE_DESCENDING,   /* descending motion ("dm0000gunship_dn", set by OnHit) */
        STATE_WAIT_TRIGGER, /* waiting for a hit on the collision object */
        STATE_STAY_TIMED,   /* staying ("dm0000gunship_st") with the time limit "second" */
        STATE_STAY,         /* staying ("dm0000gunship_st") without a time limit */
        STATE_ASCENDING,    /* ascending motion ("dm0000gunship_up") */
        STATE_BROKEN,       /* set by OnDamage; next UpdateBody runs the break */
        STATE_GONE          /* ascending motion ended; next UpdateBody deactivates and finishes */
    };

    /* The numbers of the motions of DM0000GUNSHIP.MTP. Their names in that file end in "_dn", "_st"
     * and "_up". */
    enum Motion { MOTION_DOWN = 1, MOTION_STAY = 2, MOTION_UP = 3 };

    /* m_gunFlags bits (names inferred). */
    enum GunFlag {
        FLAG_ATTACK,        /* "attack" is nonzero */
        FLAG_CHARGE_EFFECT, /* PlayRef(1) fired once m_shotTimer <= 1; cleared after Shoot */
        FLAG_NO_TIME_LIMIT, /* "second" <= 0 */
        FLAG_ENGINE_SOUND   /* plays SE_Z9047_BASHIP_FLYING_LP each update while active */
    };

    BAGunShip(Task *parent, SetAdapter *owner);
    virtual ~BAGunShip();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Allocates the gadget under the Gadget root and constructs it when the allocation succeeds
     * (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests BAGUNSHIP.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position and its rotation (converted to radians) into the character info,
     * the owner's parameters into m_params only when the owner's parameter size is 0x24
     * (SetAdapter::GetParams; otherwise m_params keeps its values) and the owner's com id; then
     * sets STATE_INIT and clears the timers, sets the health to 40 and the shot timer to
     * "interval", sets FLAG_ATTACK when "attack" is nonzero (clears it otherwise) and
     * FLAG_NO_TIME_LIMIT when "second" <= 0 (clears it otherwise, also for a NaN);
     * FLAG_CHARGE_EFFECT and FLAG_ENGINE_SOUND keep their values (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* When the model pointer is non-null, places the model at the character info's position,
     * turned about the y axis by its rotation; when m_target is non-null, moves m_target to that
     * position (name inferred). */
    void UpdateModelMatrix();
    /* The damage callback of the model's part with id 0 (name inferred). In STATE_STAY_TIMED and
     * STATE_STAY, while m_hitTimer is not above 0, a Chaos Blast, a bullet, a stick, a laser or an
     * explosion takes its damage from the health and sets m_hitTimer to 0.5. With health left the
     * result is ATTACK_RESULT_DAMAGED and SE_Z9049_BASHIP_EXPL1 is played. Otherwise (also for a
     * NaN) it is ATTACK_RESULT_DESTROYED: the state becomes STATE_BROKEN, the attacker, when there
     * is one, gets SCORE_DOOM_BA_GUN_SHIP, and SE_Z9050_BASHIP_EXPL2 is played. Every other attack
     * is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The collision callback of m_charCollision (name inferred): in STATE_WAIT_TRIGGER, the touch
     * of a player sets m_timer to 1 and the state to STATE_DESCENDING and starts the descending
     * motion. */
    void OnHit(ColliDetectArgs &args);
    /* When the DM0000GUNSHIPBRK.DFF clump is loaded, breaks that clump into pieces at the character
     * info's place (SetEffectCrash3D_R), with the y of the effect's rotation taken from the angles
     * (stMtnGetRotation) of the motion control of the model's part with id 0, or 0 without one
     * (name inferred). */
    void StartCrashEffect();
    /* With a muzzle frame, shoots a bullet of Weapon::Kind::BKBattery (Weapon::Bullet::Create) from
     * the frame's position towards the character that PlayerManager::GetPlayer returns for
     * g_player1Id (towards the origin when that character cannot be locked), but never upwards: a y
     * of the direction above 0 becomes 0 (a NaN y is left unchanged); then passes
     * SE_Z9048_BASHIP_SHOT to AudioManager::Play. Without a muzzle frame nothing happens. Returns
     * "interval" either way (a shot and its interval; name inferred). */
    float Shoot();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x48 */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
    /* 0x50 */ boost::shared_ptr<Target> m_target;
    /* 0x58 */ State m_state;
    /* 0x5C */ BAGunShipParams m_params;
    /* 0x80 */ s32 m_comId;
    /* 0x84 */ boost::weak_ptr<_stMtnPlayWork> m_motion; /* the model's motion 0 */
    /* Cleared by ReadOwner; set to 1 by OnHit and counted down in STATE_DESCENDING while the model
     * is hidden; set to "second" when the descending motion ends and counted down in
     * STATE_STAY_TIMED. */
    /* 0x8C */ float m_timer;
    /* OnDamage ignores attacks while it is > 0; an attack it accepts sets it to 0.5. Every update
     * subtracts the time from it and sets it to 0 only when the result is < 0 (a NaN stays). */
    /* 0x90 */ float m_hitTimer;
    /* 0x94 */ float m_health;
    /* 0x98 */ boost::shared_ptr<SetGenerator::Manager> m_generatorManager;
    /* 0xA0 */ float m_shotTimer;
    /* The model's frame with id 7, where shots start (name inferred). */
    /* 0xA4 */ RwFrame *m_muzzleFrame;
    /* GunFlag bits. FLAG_ATTACK: set by ReadOwner when "attack" is nonzero, cleared otherwise.
     * FLAG_CHARGE_EFFECT: where the shot check runs (STATE_STAY_TIMED and STATE_STAY with
     * FLAG_ATTACK set), set when m_shotTimer <= 0 is false, m_shotTimer <= 1 and the bit is clear
     * (then m_particleCtrl, when there is one, gets PlayRef(1)); cleared after every Shoot call,
     * also when Shoot finds no muzzle frame and does not shoot. FLAG_NO_TIME_LIMIT: set by
     * ReadOwner when "second" <= 0, cleared otherwise (also for a NaN). FLAG_ENGINE_SOUND: set in
     * STATE_DESCENDING on every update in which the model is hidden and m_timer <= 0 after the
     * subtraction (with SE_Z9046_BASHIP_WARP), cleared when the ascending motion ends (STATE_GONE);
     * while it is set, SE_Z9047_BASHIP_FLYING_LP is passed to AudioManager::Play before the state
     * switch of every update. ReadOwner, and so a reset, changes only FLAG_ATTACK and
     * FLAG_NO_TIME_LIMIT. */
    /* 0xA8 */ BitSet32 m_gunFlags;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(BAGunShip, 0xB0);

} // namespace BAGunShip

#endif
