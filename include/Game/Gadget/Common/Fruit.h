#ifndef GAME_GADGET_COMMON_FRUIT_H
#define GAME_GADGET_COMMON_FRUIT_H

#include "Game/Gadget/Gadget.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Fruit {

/* Fruit::FruitTask (class name from RTTI; the gadget's descriptor is "Fruit"): shows the model of
 * FRUIT.BIN and attaches the character info to its part 0; when that succeeds and the part's attack
 * object still exists, the constructor installs two callbacks on that attack object. While the
 * gadget waits (STATE_WAITING), OnHitBefore, or OnDamage for an accepted attack, switches it to
 * STATE_HIT. At the next update UpdateBody tries the break effect of the model's entry 1000 with
 * SE_CN34_BKFRUITS (only when the model and that entry exist). When the model has an entry 2000, it
 * then sets up part 2000 (SetupPart2000) and stays in STATE_PART_2000; otherwise it passes the
 * owner, when there is one, to SetAdapter::Deactivate and finishes the task. Behaviour inferred;
 * method names marked "(name inferred)" are not original, and the parameters' pointer, reference
 * and const spellings are inferred. */
class FruitTask : public Gadget {
  public:
    FruitTask(Task *parent, SetAdapter *owner);
    virtual ~FruitTask();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests FRUIT.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* When there is a character info, copies the owner's position and its rotation (converted to
     * radians) into it; then sets the state to STATE_RESET (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model, when there is one, at position, turned by the y, x and z angles of
     * rotation (name inferred). */
    void UpdateModelMatrix(const Vector3 *position, const Angle3 *rotation);
    /* The callback before a hit of part 0's attack (name inferred): in STATE_WAITING, switches the
     * state to STATE_HIT; in any other state it does nothing. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The damage callback of parts 0 and 2000 (name inferred). In STATE_WAITING, an attack that is
     * not a jump and whose attack object still exists gives its owner, when there is one,
     * SCORE_FRUIT, gets ATTACK_RESULT_DESTROYED and switches the state to STATE_HIT. Every other
     * attack is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Breaks the clump of the file that the model's entry 1000 names into pieces
     * (SetEffectCrash3D_R), then passes SE_CN34_BKFRUITS and the character info's position to
     * AudioManager::Play to play it; nothing happens without a model or that entry (name
     * inferred). */
    void StartBreakEffect();
    /* When the data has a model 2000 (GadgetModelInfo::HasModel), calls the model's
     * DisableAllCollisionSettings and DeleteAllModels, creates model 2000 and its collision for the
     * character info; when that succeeds and the attack object of the collision still exists,
     * registers OnDamage with that attack object. Then places the model and returns true. Otherwise
     * returns false without any of these calls (name inferred). The model pointer is not checked
     * here. */
    bool SetupPart2000();

    /* The values of m_state (names inferred). */
    enum State { STATE_RESET = 0, STATE_WAITING = 1, STATE_HIT = 2, STATE_PART_2000 = 3 };

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* STATE_RESET after construction or a reset, STATE_WAITING until an attack, STATE_HIT
     * after it and STATE_PART_2000 once part 2000 has been set up. */
    /* 0x48 */ State m_state;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(FruitTask, 0x50);

} // namespace Fruit

#endif
