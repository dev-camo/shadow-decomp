#ifndef GAME_PLAYERCONTROLUSERINPUT_H
#define GAME_PLAYERCONTROLUSERINPUT_H

#include "Game/PlayerControl.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharCommand;
class CharInfo;
struct Fn8040Vector3;
class Target;
class UnkObject_80079F8C;

/* Opaque HUD prompt indicator returned by fn_8033A9B8 and controlled by fn_8033AC24/fn_8033ABFC
 * (placeholder name; original type unknown). */
class Unk_8033A9B8;

namespace Player {
namespace Control {

/* Player::Control::UserInput (class name from RTTI, with Player::Control::ControlBase as its only
 * base): the player-input control with id 0, 0x1C bytes. Reads controller state, builds button
 * commands (and HUD prompt icons), and dispatches commands to the player or nearby interactables.
 * Member and helper names (including s_name) other than Update and Create are inferred or
 * placeholders. */
class UserInput : public ControlBase {
  public:
    struct CommandPair {
        /* 0x0 */ CharCommand *press;
        /* 0x4 */ CharCommand *release;
    };
    CHECK_SIZEOF(CommandPair, 0x8);

    UserInput(const boost::shared_ptr<PlayerBase> &player);
    virtual ~UserInput();
    /* Acquires the HUD prompt indicator via fn_8033A9B8 into m_indicator. Neither argument is
     * read. */
    virtual void fn_8009E1A4(int previousId, const InitializeArgs &args);
    /* No-op. */
    virtual void fn_8009E17C(int nextId);
    /* Reads player input, updates parallel-move / mission-slot / attack / action / stick / button
     * commands, updates HUD prompts, and dispatches or deletes built commands. */
    virtual void Update(float dt);

    /* Allocates and constructs a UserInput for player (returns null if allocation fails). */
    static ControlBase *Create(const boost::shared_ptr<PlayerBase> &player);

    /* "UserInput", passed to ControlBase (name inferred). */
    static const char *s_name;

  private:
    /* Clears the Y-button HUD prompt slot via fn_8016EEF0 when the player's HUD entry exists. */
    void fn_8009FA44();
    /* Maps cmdX, cmdB, and cmdY to HUD prompt icon indices and updates the player's HUD entry
     * (and vehicle type when cmdB holds a GetOnVehicleCommand). cmdA is unused and the A slot is
     * always set to 0 via fn_8016EF00. */
    void fn_8009FA8C(const CommandPair *cmdX, const CommandPair *cmdA, const CommandPair *cmdB,
                     const CommandPair *cmdY);
    /* Populates cmdX/cmdA/cmdB/cmdY and targetA/targetB based on player state, nearby targets,
     * interactables, vehicles, and rails. */
    void fn_8009FD64(const UnkObject_80079F8C *input, const Fn8040Vector3 &moveDir,
                     boost::shared_ptr<CharInfo> &targetA, boost::shared_ptr<CharInfo> &targetB,
                     CommandPair *cmdX, CommandPair *cmdA, CommandPair *cmdB, CommandPair *cmdY);
    /* Converts stick input into a world-space movement vector using camera/ground basis. */
    Fn8040Vector3 fn_800A13C4(const UnkObject_80079F8C *input);
    /* Returns true when LightDash is available and a valid unobstructed target with flag 0x8 is
     * within s_lightDashDistance. */
    bool fn_800A14E4(const Fn8040Vector3 &moveDir);
    /* Returns true when target is non-expired and either unobstructed or the collision hit belongs
     * to target's own CharInfo. */
    bool fn_800A1664(const boost::weak_ptr<Target> &target);
    /* Returns true when parallel-move input (button bit 0x100) is held and allowed. */
    bool fn_800A18B0(const UnkObject_80079F8C *input);
    /* Returns false and requests control id 2 when idle timer (input->field_0x84) >= 10.0f;
     * otherwise returns true. */
    bool fn_800A191C();

  public:
    /* 0x14 */ boost::shared_ptr<Unk_8033A9B8> m_indicator;
};
CHECK_SIZEOF(UserInput, 0x1C);

} // namespace Control
} // namespace Player

extern "C" {
/* Returns a shared pointer to the HUD prompt indicator (USA (GUPE8P) 0x8033A9B8). */
boost::shared_ptr<Unk_8033A9B8> fn_8033A9B8(void);
/* Sets the indicator's position (USA (GUPE8P) 0x8033ABFC; indicator and pos must be non-null). */
void fn_8033ABFC(Unk_8033A9B8 *indicator, const Fn8040Vector3 *pos);
/* Sets the indicator's visibility byte (USA (GUPE8P) 0x8033AC24; indicator must be non-null). */
void fn_8033AC24(Unk_8033A9B8 *indicator, bool visible);
}

#endif
