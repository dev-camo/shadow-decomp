#ifndef GAME_GADGET_COMMON_BLASTBREAK_H
#define GAME_GADGET_COMMON_BLASTBREAK_H

#include "Game/Gadget/Gadget.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class GadgetCharInfo;
class GadgetModelInfo;
namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

/* BlastBreak (class name from RTTI; the gadget's descriptor is "BREAK_BLAST"): a breakable object
 * of the BLASTBREAK.BIN model. The constructor registers OnDamage with the attack object of the
 * model's part "col" when attaching the character info to that part (EnableCollisionSetting)
 * returns true and the attack object still exists. ReadOwner sets the state to STATE_RESET; the
 * first update after that switches it to STATE_WAITING. OnDamage switches an accepted attack's
 * STATE_WAITING to STATE_HIT, and the first update whose state switch then reads STATE_HIT calls
 * SetAdapter::Deactivate on the owner when there is one (Gadget::Deactivate) and finishes the task
 * (behaviour inferred). Each update advances the model when there is one (GadgetModelInfo::Update)
 * before that switch. Member names, and the method names marked "(name inferred)", are not
 * original; the parameters' pointer, reference and const spellings are inferred. */
class BlastBreak : public Gadget {
  public:
    BlastBreak(Task *parent, SetAdapter *owner);
    virtual ~BlastBreak();
    /* Advances the model when there is one (GadgetModelInfo::Update), then reads the state:
     * STATE_RESET switches to STATE_WAITING, STATE_HIT calls SetAdapter::Deactivate on the owner
     * when there is one and finishes the task, and the other states do nothing. The model update
     * runs before the state switch. */
    virtual void UpdateBody(float dt);
    /* Calls ReadOwner (which sets STATE_RESET) and UpdateModelMatrix, then the model's DrawDebug;
     * the model pointer is not checked. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root when its allocation succeeds (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests BLASTBREAK.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position and rotation into the character info (whose pointer is not
     * checked) and sets the state to STATE_RESET (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* When there is a model, passes it the character info's matrix (name inferred). */
    void UpdateModelMatrix();
    /* The damage callback of the part "col" (name inferred). In STATE_WAITING a Chaos Blast
     * switches the state to STATE_HIT and gets ATTACK_RESULT_DESTROYED, and its attacker, when
     * there is one, gets SCORE_BLAST_OBJ. Every other attack is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* The values of m_state (names inferred, as in BreakObj, whose state machine is the same). */
    enum State { STATE_RESET = 0, STATE_WAITING = 1, STATE_HIT = 2 };

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* STATE_RESET after ReadOwner, STATE_WAITING from the next update, STATE_HIT after an
     * accepted attack. */
    /* 0x40 */ State m_state;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(BlastBreak, 0x48);

#endif
