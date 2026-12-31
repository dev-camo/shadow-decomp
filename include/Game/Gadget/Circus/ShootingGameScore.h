#ifndef GAME_GADGET_CIRCUS_SHOOTINGGAMESCORE_H
#define GAME_GADGET_CIRCUS_SHOOTINGGAMESCORE_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/System/BitSet.h"
#include "Game/System/MaterialState.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace ShootingGame {

/* ShootingGame::Score (class name from RTTI; the gadget's descriptor is "SHOOTING_PANEL"): a panel
 * that takes part in the game of the shooting game table entry that its "Id" parameter names (see
 * ShootingGameManagerTask.h). It shows model 0 until the entry is started. An attack in
 * STATE_WAITING records the attacker and starts the entry unless it is started already. The panel
 * then plays the "hit" motion with model 1 and after it the "act" motion with model 2, whose 16
 * score parts show the entry's count in colour. After the "act" motion, or once the entry is reset
 * (a Chaos Blast does this), the panel waits (two seconds from the motion states) and, if its
 * attack started the entry, passes the attacker to the table's Finish before it finishes (behaviour
 * inferred). Method names marked "(name inferred)" are not original; all member names are
 * inferred. */
class Score : public Gadget {
  public:
    /* The values of m_state (names inferred). Nothing uses 4. */
    enum State {
        STATE_START = 0,      /* after construction or a reset, until the next update */
        STATE_WAITING = 1,    /* for the entry to start */
        STATE_HIT_MOTION = 2, /* plays the "hit" motion */
        STATE_ACT_MOTION = 3, /* plays the "act" motion and shows the count */
        STATE_FINISHING = 5,  /* until m_timer has run out */
        STATE_FINISHED = 6
    };

    /* The bits of m_hitFlags (name inferred). */
    enum HitFlag { HIT_FLAG_STARTED_GAME = 0 /* this panel's attack started the entry */ };

    Score(Task *parent, SetAdapter *owner);
    virtual ~Score();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);
    virtual bool IsFinished();

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests SHOOTINGGAMESCORE.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position, rotation and "Id" parameter, resets the state, the timer and the
     * shown count and clears m_scoreMaterials (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model at the character info's position and rotation (name inferred). */
    void UpdateModelMatrix();
    /* Takes the model away before another one is selected: calls its DisableAllMaterialSettings,
     * DisableAllCollisionSettings, ReleaseAllMotions and DeleteAllModels (name inferred). */
    void ClearModel();
    /* Selects model index, attaches the character info and registers OnDamage with the attack
     * object of part 0; for model 2 it also fills m_scoreMaterials (name inferred). */
    void SetupModel(int index);
    /* The attack object's callback (name inferred). */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* The number of score parts of model 2 (name inferred). */
    static const int kScorePartCount = 16;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* The owner of the attack object of the last attack in STATE_WAITING. */
    /* 0x40 */ boost::weak_ptr<CharInfo> m_attacker;
    /* 0x48 */ int m_id; /* the "Id" parameter */
    /* 0x4C */ State m_state;
    /* 0x50 */ float m_timer;
    /* The entry's word at 0x10 that the score parts show, -1 after a reset. */
    /* 0x54 */ int m_count;
    /* The material states of the score parts; null after a reset, until model 2 is set up. */
    /* 0x58 */ MaterialState *m_scoreMaterials[kScorePartCount];
    /* 0x98 */ BitSet32 m_hitFlags; /* HitFlag bits */
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(Score, 0xA0);

} // namespace ShootingGame

#endif
