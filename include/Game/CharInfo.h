#ifndef GAME_CHARINFO_H
#define GAME_CHARINFO_H

#include "Game/fn_8040_vector_types.h"
#include "Game/PlayerManage.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharCommand;

/* CharInfo (class name from RTTI): the 0x64-byte base class of the character infos of gadgets,
 * enemies, bosses and other objects (GadgetCharInfo, EnemyCharInfo, BossCharInfo, ...). The layout
 * comes from its constructor; only the position and rotation are named (names inferred). The vtable
 * pointer sits at 0x38, after the members declared before the first virtual function. */
class CharInfo {
  public:
    /* 0x00 */ Vector3 m_position;
    /* 0x0C */ UnkRotation3 m_rotation; /* radians */
    /* ElecSecurityCode passes field_0x18 and field_0x24 to fn_804103E8 as the velocity and the
     * acceleration (roles inferred); Meteor stores its movement for the update in field_0x18 and
     * adds it to the position. */
    /* 0x18 */ Vector3 field_0x18;
    /* 0x24 */ Vector3 field_0x24;
    /* The order of the three rotations, 0 to 2 (see fn_8001E070). The North American Xbox release
     * checks the one that a collision setting has for the object: "illegal rotate order"
     * (0x17D540). */
    /* 0x30 */ s32 m_rotateOrder;
    /* 0x34 */ u32 field_0x34;

    /* Stores arg0 at 0x50 (behaviour inferred). Callers pass various small constants, for example
     * 1, 5, 0x33 and 0xAC directly and 0x58 to 0x8C through the gadget character info factories,
     * which may be ids. */
    CharInfo(int arg0);
    virtual ~CharInfo();
    /* The remaining virtual functions are named after their implementations in CharInfo's vtable
     * (0x8053D540), in slot order, except ReceiveCommand. The purpose of the others is unknown.
     * fn_8007A4CC stores its argument at 0x54 (callers pass -1 or forward a value; type inferred).
     *
     * ReceiveCommand is what every sender calls with a new command; the overrides pass it on to a
     * command unit or delete it. Its name is inferred from GadgetCharInfo::PrepareReceiveCommand,
     * which creates the unit. fn_801DC97C takes a command as well; its overrides read the command
     * type at 0x4 and the flags at 0x7. */
    virtual void fn_8007A4CC(int arg0) {
        field_0x54 = arg0;
    }
    virtual void ReceiveCommand(CharCommand *command);
    virtual void fn_801DC97C(CharCommand *command);
    /* CharInfo's implementations return 0; the overrides return 0, 1 or another character info's
     * result. The callers of all but fn_80078B3C (none found) test only the low byte of the
     * result, so bool is inferred. */
    virtual bool fn_80078B2C() {
        return false;
    }
    virtual bool fn_80078B34() {
        return false;
    }
    virtual bool fn_80078B3C() {
        return false;
    }
    virtual bool fn_80078B44() {
        return false;
    }
    virtual bool fn_80078B4C() {
        return false;
    }
    virtual bool fn_80073634() {
        return false;
    }

    /* Stores value in the word at 0x5C (name inferred).
     * Matching workaround: this inline member stands for an unknown original accessor. Called
     * through a smart pointer, an inline member leaves the smart pointer's operator-> out of line,
     * as the character info factories at 0x8015CB88 and 0x8015CD90 and the Researcher's factory do
     * where they store this word; a plain member store expands the operator in place. Revisit when
     * the original accessor is identified. */
    void SetField0x5C(s32 value) {
        field_0x5C = value;
    }
    /* Returns the word at 0x5C (name inferred). The original has one copy, at 0x800AB514 in USA
     * (GUPE8P), after the constructor of Player::ExternalOption, the first function in the link
     * that calls it (0x800AB4D4). */
    s32 GetField0x5C() const {
        return field_0x5C;
    }
    /* Returns the pointer at 0x60 (name inferred). The original has one copy, at 0x80087F84 in
     * USA (GUPE8P), with three callers: 0x80087E64 and 0x800AAEB8 through a shared pointer to a
     * Player::PlayerBase and 0x801B682C through a shared pointer to a CharInfo. The first of them
     * loads the float only after it has set up the next argument (0x80087E68-0x80087E70), which
     * this compiler does for a pointer to float; through a pointer to const float the load comes
     * first. */
    float *GetField0x60() const {
        return field_0x60;
    }
    /* Stores value in the pointer at 0x60 (name inferred).
     * Matching workaround: as SetField0x5C, this inline member stands for an unknown original
     * accessor. fn_800AAE14 of PlayerOption.cpp calls the operator-> of both smart pointers and
     * GetField0x60 out of line where it copies this pointer (0x800AAEB4-0x800AAEC8), which this
     * compiler does only for the arguments of an inline call that is a whole statement; a plain
     * member store expands them in place (fn_800AAE14 0xDC bytes against 0xE8). Revisit with
     * SetField0x5C. */
    void SetField0x60(float *value) {
        field_0x60 = value;
    }
    /* Returns the word at 0x50 (name inferred).
     * Matching workaround: like SetField0x50, this inline member stands for an unknown original
     * accessor. fn_801C067C switches on this word through a smart pointer: the original calls
     * the smart pointer's operator-> out of line and reads the word in place (the bl at
     * 0x801C0794 in the USA release, 0x801C0AF8 in the Japanese one and 0x801C0B34 in the PAL
     * one, to the operator-> copy at 0x80096434, 0x800966E8 and 0x80096724). The not yet
     * recovered switches on this word at 0x8009616C, 0x80096268, 0x80097178 and 0x800A0D60 (USA)
     * call it out of line the same way, as does BirdBase's contact scan (Game/BirdBase.cpp).
     * Switching on the member itself expands operator-> in place (fn_801C067C is then 3 words
     * shorter). fn_8015BB28
     * (Game/GadgetCharCollision.cpp) needs the accessor as well; the other readers of the word
     * known so far compile the same with either spelling. No out-of-line copy of the accessor is
     * known. Revisit when the original accessor is identified. */
    s32 GetField0x50() const {
        return field_0x50;
    }
    /* Stores value in the word at 0x50 (name inferred).
     * Matching workaround: as SetField0x5C, this inline member stands for an unknown original
     * accessor; the Catapult gadget's command handler calls the operator-> of its character info
     * pointer out of line where it stores this word. Revisit with SetField0x5C. */
    void SetField0x50(s32 value) {
        field_0x50 = value;
    }
    /* Copies at most 15 characters of name to the bytes at 0x3C and clears the byte at 0x4C
     * (0x801DC984, behaviour from its body). The gadget character info factories pass the
     * gadget's name; GadgetPickup::PickupBaseTask uses these characters as its task name. */
    void fn_801DC984(const char *name);

    /* The characters that fn_801DC984 stores. The constructor stores an empty string here and
     * clears the word at 0x4C; fn_801DC984 copies at most 15 characters and clears the first byte
     * of field_0x4C. */
    /* 0x3C */ char field_0x3C[0x10];
    /* 0x4C */ u32 field_0x4C;
    /* 0x50 */ s32 field_0x50; /* the constructor's arg0 */
    /* 0x54 */ s32 field_0x54; /* set by fn_8007A4CC; PlayerBase compares it with 0 as signed */
    /* Slot index in UnkCharInfoTable_800DDF20::field_0x0; initialized to -1 by the constructor,
     * written by fn_801DCD8C, and read by fn_801DCCF4 (inferred from their bodies). */
    /* 0x58 */ s32 field_0x58;
    /* 0x5C */ s32 field_0x5C; /* cleared by the constructor */
    /* The constructor stores the address of g_gameState.frameTime.characterFrameTime here; the
     * FootingMovable gadget adds the float it points to onto its sync time at every update. */
    /* 0x60 */ float *field_0x60;
};
CHECK_SIZEOF(CharInfo, 0x64);

/* An empty shared pointer that callers pass where no character info is wanted (behaviour inferred
 * from its uses). */
extern boost::shared_ptr<CharInfo> lbl_805EE698;

/* Another default-constructed shared pointer of the same kind, set up by the start-up function
 * at 0x801DCABC (behaviour inferred from its uses). */
extern boost::shared_ptr<CharInfo> lbl_805EF980;

extern "C" {
/* Returns 0 for arg1 0x27, otherwise fn_802063BC's result (return type inferred, the gadgets
 * ignore it). */
int fn_8020642C(const boost::shared_ptr<CharInfo> &charInfo, int arg1);
/* Builds the character info's world matrix: the identity, then its position and its three
 * rotations, in the order that m_rotateOrder selects; does nothing when matrix is null
 * (behaviour inferred from its body). */
void fn_8015CEA0(const CharInfo *info, Matrix34 *matrix);
/* Returns value (its body is a single blr). Weapon::ChaosSpear::ChaosSpear passes
 * m_rotateOrder through it to fn_8040FFBC. */
int fn_801DBD00(int value);
/* True when the character info's field_0x5C is 1 and its field_0x50 is 1, 2 or 3 (defined in
 * Meteor.cpp; behaviour from its body). */
bool fn_8021C958(const boost::shared_ptr<CharInfo> &info);
}

#endif
