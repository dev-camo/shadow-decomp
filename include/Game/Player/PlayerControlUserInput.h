#ifndef GAME_PLAYER_PLAYERCONTROLUSERINPUT_H
#define GAME_PLAYER_PLAYERCONTROLUSERINPUT_H

#include "Game/Player/PlayerControl.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharCommand;
class CharInfo;
struct Vector3;
class Target;
class VehicleArrow;

namespace Player {
namespace Control {

/* Player::Control::UserInput (class name from RTTI): the control of the user, 0x1C bytes. It reads
 * the user's input, builds commands from it (and the icons that show what the buttons do) and sends
 * them to the player or to what the player can use nearby. The names of the members and helpers
 * (including s_name) other than Update and Create are inferred. */
class UserInput : public ControlBase {
  public:
    struct CommandPair {
        /* 0x0 */ CharCommand *press;
        /* 0x4 */ CharCommand *release;
    };
    CHECK_SIZEOF(CommandPair, 0x8);

    UserInput(const boost::shared_ptr<PlayerBase> &player);
    virtual ~UserInput();
    /* Acquires the vehicle arrow via VehicleArrow::Create into m_indicator. Neither argument is
     * read. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* No-op. */
    virtual void Finalize(Type::Id nextId);
    /* Reads player input, updates parallel-move / mission-slot / attack / action / stick / button
     * commands, updates HUD prompts, and dispatches or deletes built commands. */
    virtual void Update(float dt);

    /* Allocates and constructs a UserInput for player (returns null if allocation fails). */
    static ControlBase *Create(const boost::shared_ptr<PlayerBase> &player);

    /* "UserInput", passed to ControlBase (name inferred). */
    static const char *s_name;

  private:
    /* Clears the command of Y in the player's ActionButtons when StageStatus::GetPlayer does not
     * return null. */
    void ClearCommandY();
    /* Stores what cmdX, cmdB, and cmdY do as the commands of the player's ActionButtons (and the
     * vehicle's kind when cmdB holds a GetOnVehicleCommand). cmdA is unused and the command of A is
     * always COMMAND_A_NONE. */
    void UpdateActionButtons(const CommandPair *cmdX, const CommandPair *cmdA,
                             const CommandPair *cmdB, const CommandPair *cmdY);
    /* Populates cmdX/cmdA/cmdB/cmdY and targetA/targetB based on player state, nearby targets,
     * interactables, vehicles, and rails. */
    void SetupCommands(const PlayerInput *input, const Vector3 &moveDir,
                       boost::shared_ptr<CharInfo> &targetA, boost::shared_ptr<CharInfo> &targetB,
                       CommandPair *cmdX, CommandPair *cmdA, CommandPair *cmdB, CommandPair *cmdY);
    /* Converts stick input into a world-space movement vector using camera/ground basis. */
    Vector3 GetMoveDirection(const PlayerInput *input);
    /* Returns true when the ability LightDash is set and a valid unobstructed target with flag 0x8
     * is within s_lightDashDistance. */
    bool CanLightDash(const Vector3 &moveDir);
    /* Returns true when target is non-expired and either unobstructed or the collision hit belongs
     * to target's own CharInfo. */
    bool IsPathClear(const boost::weak_ptr<Target> &target);
    /* Returns true when parallel-move input (button bit 0x100) is held and allowed. */
    bool IsParallelMovePressed(const PlayerInput *input);
    /* Returns false and requests the control Npc when the idle time (input->m_idleTime) is >=
     * 10.0f; otherwise returns true. */
    bool CheckIdleTime();

  public:
    /* The arrow shown over a vehicle or character the player can use. Empty when the arrow's
     * shared project is not loaded (VehicleArrow::Initialize, called by PlayerShadow's
     * constructor). The vehicle path checks it before use; the path for a ridden character (case
     * 0xC of the ride type) calls it without a check (USA (GUPE8P) 0x800A0E38). */
    /* 0x14 */ boost::shared_ptr<VehicleArrow> m_indicator;
};
CHECK_SIZEOF(UserInput, 0x1C);

} // namespace Control
} // namespace Player

#endif
