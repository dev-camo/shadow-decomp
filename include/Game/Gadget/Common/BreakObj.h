#ifndef GAME_GADGET_COMMON_BREAKOBJ_H
#define GAME_GADGET_COMMON_BREAKOBJ_H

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

/* BreakObj (class name from RTTI; the gadget's descriptor is "BRK_OBJ"): a breakable object of the
 * BREAKOBJ.BIN model whose "kind" parameter selects the model entry. The constructor reads the kind
 * (m_kind has no other initial value, so when the owner's parameter size is not 4 it keeps what the
 * allocation held), sets up the model entry of that kind and, when attaching the character info to
 * that entry's part (EnableCollisionSetting) returns true and the part's attack object still
 * exists, registers OnDamage with that attack object. The constructor does not check the model
 * pointer before its own calls: a failed GadgetModelInfo allocation stores null and the constructor
 * still calls the model's CreateModel. The first update after construction enters STATE_WAITING;
 * OnDamage enters STATE_HIT for an accepted attack, and the first update whose state switch then
 * reads it starts the break effect, calls SetAdapter::Deactivate on the owner and finishes the task
 * (behaviour inferred). Each update runs the model update before that switch. All member names, and
 * the method names marked "(name inferred)", are not original; the parameters' pointer, reference
 * and const spellings are inferred. */
class BreakObj : public Gadget {
  public:
    /* The values of m_kind, named after the models BRKOBJGUN.DFF and BRKOBJBK.DFF of
     * BREAKOBJ.BIN. */
    enum Kind { KIND_GUN = 0, KIND_BK = 1 };

    /* The values of m_state (names inferred). */
    enum State {
        STATE_START = 0, /* after construction, until the first update */
        STATE_WAITING = 1,
        STATE_HIT = 2 /* after an accepted attack; the next update breaks the object */
    };

    BreakObj(Task *parent, SetAdapter *owner);
    virtual ~BreakObj();
    /* Advances the model when there is one (GadgetModelInfo::Update), then reads the state:
     * STATE_START switches to STATE_WAITING; STATE_HIT calls StartBreakEffect, calls
     * SetAdapter::Deactivate on the owner (the owner pointer is not checked) and finishes the task.
     * The model update runs before the state switch (name inferred). */
    virtual void UpdateBody(float dt);
    /* ReadOwner and UpdateModelMatrix, then nothing more without a model. When the kind read
     * differs from m_loadedKind and the table that CreateModel searches has no entry of that kind
     * (GadgetModelInfo::HasModel), it returns without calling the model's DrawDebug. When there is
     * such an entry, it stores the kind in m_loadedKind, calls the model's
     * DisableAllCollisionSettings and DeleteAllModels and sets up the new kind's entry as the
     * constructor does (registering OnDamage under the same conditions). With an unchanged kind, or
     * after that setup, it calls the model's DrawDebug. The state is left unchanged (name
     * inferred). */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root when its allocation succeeds (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests BREAKOBJ.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position and rotation into the character info (whose pointer is not
     * checked), then copies the kind parameter into m_kind only when the owner's parameter size
     * is 4 (SetAdapter::GetParams; otherwise m_kind keeps its value) (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* When there is a model, places it at the character info's position, turned by the y angle
     * of its rotation (name inferred). */
    void UpdateModelMatrix();
    /* The damage callback of the kind's part (name inferred). In STATE_WAITING, an attack that is
     * not a jump and whose attack object still exists gives its owner, when there is one,
     * SCORE_BREAK_OBJ_GUN for KIND_GUN or SCORE_BREAK_OBJ_BK for KIND_BK (nothing for another
     * kind), gets ATTACK_RESULT_DESTROYED and switches the state to STATE_HIT. Every other attack
     * is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Does nothing without a model or without a model entry 1000 plus the kind
     * (GadgetModelInfo::GetPartInfo). Otherwise breaks the clump that ResourceManager::GetData
     * returns for the file the entry names (not checked) into pieces at the character info's place,
     * with a speed of 1.3 (SetEffectCrash3D_R). When that file name is BRKOBJGUNCRSH.DFF it then
     * passes SE_CN28_BREAKGUN and the character info's position to AudioManager::Play; for any
     * other name SE_CN29_BREAKBK, and then it plays COMMON_EFFECT_BKBROBJ at the character info's
     * position raised by 10 on the y axis (PlayCommonEffect; the returned weak pointer is
     * discarded) (name inferred). */
    void StartBreakEffect();

    static const char *s_name;

    /* The kind whose model entry the constructor or ResetFromOwner last set up (name inferred). */
    /* 0x30 */ s32 m_loadedKind;
    /* 0x34 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x3C */ GadgetModelInfo *m_model;
    /* 0x40 */ s32 m_kind; /* Kind; the "kind" parameter */
    /* 0x44 */ State m_state;
};
CHECK_SIZEOF(BreakObj, 0x48);

#endif
