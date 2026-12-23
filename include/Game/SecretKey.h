#ifndef GAME_SECRETKEY_H
#define GAME_SECRETKEY_H

#include "Game/EffectElement.h"
#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetModelInfo.h"
#include "Game/Target.h"
#include "Game/VacuumObject.h"
#include "Game/GadgetCharCollision.h"
#include "Game/fn_8011BE9C.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace SecretKey {

/* SecretKey::SecretKey (class name from RTTI; the gadget's descriptor is "SECRETKEY"): a key with
 * model 0xDE, effect 0x8D at its position and a Target. Construction and a reset set STATE_RESET.
 * UpdateBody first updates the model, which can run the collision callback, and then reads the
 * state. The callback sets STATE_TAKEN whenever fn_8015AC84 is true for the hit, whatever the
 * state was. In STATE_RESET the key finishes if its id is already in the file's key list and
 * otherwise moves to STATE_WAITING. In STATE_TAKEN it passes its id to fn_8011BED0 (stored only
 * when the list has a free entry), requests sound 0xE017 from fn_801D560C, whose result is not
 * checked, and finishes. A hit for which fn_8015AC84 returns true, reported by the model update of
 * the first update after construction or a reset, therefore takes the STATE_TAKEN path without the
 * list check; a rejected hit leaves STATE_RESET, and the list check runs (behaviour inferred).
 * Method and member names are inferred. */
class SecretKey : public Gadget {
  public:
    /* The values of m_state (names inferred). An enumeration: the PS2 release (SLUS-21261) keeps
     * the state in one byte (0x35B178), the size of a small enumeration there. Nothing in
     * SecretKey.cpp stores STATE_VACUUMED; the RC1 prototype (disc ID GUPP8P) stores it in its
     * command handler when a character starts to pull the key in (see VacuumSecretKey). */
    enum State { STATE_RESET = 0, STATE_WAITING = 1, STATE_TAKEN = 2, STATE_VACUUMED = 3 };

    SecretKey(Task *parent, UnkGadgetOwner_800C9CD0 *owner);
    virtual ~SecretKey();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner);

    /* Creates the gadget under task layer 11 (name inferred). */
    static void Create(UnkGadgetOwner_800C9CD0 *owner);

    /* Copies the owner's position, rotation and key id into the gadget and clears m_state (name
     * inferred). */
    void ReadOwner(UnkGadgetOwner_800C9CD0 *owner);
    /* Places the model, while there is one, at the character info's position and rotation, then
     * passes that position to the effect, when its lock is not null, and to the Target, when
     * there is one (name inferred). */
    void UpdateModelMatrix();
    /* The model's collision callback: a hit for which fn_8015AC84 is true sets STATE_TAKEN, in
     * any state (name inferred). */
    void OnCollision(ColliDetectArgs &args);
    /* Passes m_keyId and 1 to fn_801690D0 for UnkManager_800CB69C's table (which ignores ids
     * outside 0-255 and a missing table), passes the gadget to fn_8015A794 and sets Task flag 0x01
     * (name inferred). */
    void Finish();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ State m_state;
    /* 0x44 */ boost::weak_ptr<Effect::System::EffectElement> m_effect; /* effect 0x8D */
    /* The owner's byte that fn_800C9E50 widens (the value sibling gadgets store as m_comId); the
     * id the key list stores (name inferred). */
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
    /* Passes the key's id to fn_8011BED0 and requests sound 0xE017, as SecretKey does in
     * STATE_TAKEN. */
    virtual void fn_80238180();

    /* 0x08 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x10 */ s32 m_keyId;
};
CHECK_SIZEOF(VacuumSecretKey, 0x14);

} // namespace SecretKey

/* The file's list of five key ids, in which -1 marks a free entry (behaviour inferred; the
 * original names are unknown, and the bool and u32 results and the s32 parameter are inferred). */
extern "C" {
/* Copies the list into the five words at 0x4C of the record of UnkObject_800BB74C that
 * lbl_8057D6A0.field_0xA8.field_0x4 selects and returns true; returns false without copying when
 * UnkObject_800BB74C::Instance returns null. Its only caller is fn_80204D00. */
bool fn_8011BDA4(void);
/* Sets every entry to -1, then copies those five words back when UnkObject_800BB74C::Instance does
 * not return null. Its callers are the SECRETKEY descriptor's first hook and fn_80335808, which
 * calls it when byte 0xB1 of lbl_8057D6A0 is set. */
void fn_8011BE14(void);
/* fn_8011BE9C, declared in Game/fn_8011BE9C.h, returns the number of entries that are not -1. Its
 * callers are the SECRETDOOR gadget and fn_803357B8, which returns 0 instead when byte 0xB1 of
 * lbl_8057D6A0 is set. */
/* Stores id in the first entry that is -1, passes the address of field_0x724 of UnkManager_80079808
 * to fn_803357F4 and returns true; returns false when no entry is -1. Its only caller in the
 * retail games is SecretKey::UpdateBody. */
bool fn_8011BED0(s32 id);
}

#endif
