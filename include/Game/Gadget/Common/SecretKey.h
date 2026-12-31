#ifndef GAME_GADGET_COMMON_SECRETKEY_H
#define GAME_GADGET_COMMON_SECRETKEY_H

#include "Game/Effect/EffectElement.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/Target.h"
#include "Game/Common/VacuumObject.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace SecretKey {

/* SecretKey::SecretKey (class name from RTTI; the gadget's descriptor is "SECRETKEY"): a key with
 * the model of SECRETKEY.BIN, COMMON_EFFECT_TWINKLE_A at its position and a Target. Construction
 * and a reset set STATE_RESET. UpdateBody first updates the model, which can run the collision
 * callback, and then reads the state. The callback sets STATE_TAKEN whenever a player touches the
 * key, whatever the state was. In STATE_RESET the key finishes if its id is already in the file's
 * key list and otherwise moves to STATE_WAITING. In STATE_TAKEN it passes its id to AddKey (stored
 * only when the list has a free entry), requests SE_SY23_GETKEY from AudioManager::Play, whose
 * result is not checked, and finishes. A touch that the model update of the first update after
 * construction or a reset reports therefore takes the STATE_TAKEN path without the list check
 * (behaviour inferred). Method and member names are inferred. */
class SecretKey : public Gadget {
  public:
    /* The values of m_state (names inferred). An enumeration: the PS2 release (SLUS-21261) keeps
     * the state in one byte (0x35B178), the size of a small enumeration there. Nothing in
     * SecretKey.cpp stores STATE_VACUUMED; the RC1 prototype (disc ID GUPP8P) stores it in its
     * command handler when a character starts to pull the key in (see VacuumSecretKey). */
    enum State { STATE_RESET = 0, STATE_WAITING = 1, STATE_TAKEN = 2, STATE_VACUUMED = 3 };

    SecretKey(Task *parent, SetAdapter *owner);
    virtual ~SecretKey();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests SECRETKEY.BIN and calls LoadKeys, which clears the key list and copies it back from
     * the current stage's record when SaveData::Instance does not return null (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position, rotation and key id into the gadget and clears m_state (name
     * inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model, while there is one, at the character info's position and rotation, then
     * passes that position to the effect, when its lock is not null, and to the Target, when
     * there is one (name inferred). */
    void UpdateModelMatrix();
    /* The model's collision callback: the touch of a player sets STATE_TAKEN, in any state (name
     * inferred). */
    void OnCollision(ColliDetectArgs &args);
    /* Turns the switch of m_keyId on (SwitchManager), calls Gadget::Deactivate and finishes the
     * task (name inferred). */
    void Finish();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ State m_state;
    /* COMMON_EFFECT_TWINKLE_A */
    /* 0x44 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* The owner's com id (SetAdapter::GetComId), which is the key's id in the key list (name
     * inferred). */
    /* 0x4C */ s32 m_keyId;
    /* 0x50 */ boost::shared_ptr<Target> m_target;
};
CHECK_SIZEOF(SecretKey, 0x58);

/* SecretKey::VacuumSecretKey (class name from the RTTI of the RC1 prototype, with VacuumObject as
 * its only base; compare Balloon::VacuumBalloon): the key's model while a character pulls it in.
 * The prototype's SecretKey creates it in a command handler (0x8011B160 there, through the function
 * at 0x8011AC28). The retail games have neither function and nothing else of the class, as the
 * linker drops what is not used. That they still compile it is inferred from the order of the
 * file's strings: the class names in the RTTI of Task, Gadget and SecretKey come after the strings
 * of the functions, and without this class they come before them. The functions are the
 * prototype's (0x8011B064, 0x8011AF60, 0x8011AEFC and 0x8011A9DC). */
class VacuumSecretKey : public VacuumObject {
  public:
    VacuumSecretKey(VacuumCommand *command, boost::shared_ptr<GadgetModelInfo> model, s32 keyId);
    virtual ~VacuumSecretKey();
    /* Advances the base object; then, when the model is not null, places the model at the
     * object's position and rotation and advances it by dt. */
    virtual void Update(float dt);
    /* Passes the key's id to AddKey and requests SE_SY23_GETKEY, as SecretKey does in
     * STATE_TAKEN. */
    virtual void OnArrived();

    /* 0x08 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x10 */ s32 m_keyId;
};
CHECK_SIZEOF(VacuumSecretKey, 0x14);

/* The functions of the file's list of five key ids, in which -1 marks a free entry (behaviour
 * inferred). Their names and namespace, the bool and u32 results and the s32 parameter are
 * inferred. */

/* Copies the list to StageRecord::secretKeys of the current stage's record in the save data and
 * returns true; returns false without copying when SaveData::Instance returns null. Its only caller
 * is GoalAction::SaveResult. */
bool SaveKeys();
/* Sets every entry to -1, then copies the IDs of that record back when SaveData::Instance does not
 * return null. Its callers are SecretKey::Initialize and KeyCount::Reset, which calls it when
 * g_gameState.currentStage.isBoss is set. */
void LoadKeys();
/* Returns the number of entries that are not -1, the keys found in the stage. Its callers are the
 * SECRETDOOR gadget, which compares the result with a signed member as unsigned (cmplw at USA
 * (GUPE8P) 0x8011B8D4), and KeyCount::Get, which returns 0 instead when
 * g_gameState.currentStage.isBoss is set. */
u32 GetKeyCount();
/* Stores id in the first entry that is -1, calls KeyCount::MarkChanged and returns true; returns
 * false when no entry is -1. Its only caller in the retail games is SecretKey::UpdateBody. */
bool AddKey(s32 id);

} // namespace SecretKey

#endif
