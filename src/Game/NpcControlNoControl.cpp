/* Game/NpcControlNoControl.cpp (filename from RTTI
 * "@unnamed@NpcControlNoControl_cpp@::NpcNoControl"). A no-op Player::Control::ControlBase used
 * when an NPC has no active control. */
#include "Game/NpcControlNoControl.h"
/* Matching workaround: nothing in this file uses the default parameters. The first copy of their
 * instance pointer (USA (GUPE8P) 0x805EE2F0) comes from a file that is linked behind the one with
 * the player manager's pointer (0x805EE2E8, see Game/SonicMotion.cpp) and in front of
 * Game/NpcControlRestartFollow.cpp. If the other file is SonicMotion.cpp, only this one is left, so
 * this choice is as much inferred as that one. Revisit if something shows which files have the two
 * pointers. */
#include "Game/TGameDefaultParam.h"
#include "layout_check.h"

using Player::PlayerBase;
using Player::Control::ControlBase;
using Player::Control::InitializeArgs;

namespace {

/* NpcNoControl (class name from RTTI, with Player::Control::ControlBase as its only base): empty
 * control implementation with id 3 and name "NpcNoControl". */
class NpcNoControl : public ControlBase {
  public:
    NpcNoControl(const boost::shared_ptr<PlayerBase> &player)
        : ControlBase(player, s_name, Player::Control::Type::NoControl) {}
    virtual ~NpcNoControl();
    virtual void Initialize(Player::Control::Type::Id previousId, const InitializeArgs &args);
    virtual void Finalize(Player::Control::Type::Id nextId);
    virtual void Update(float dt);

    /* "NpcNoControl", passed to ControlBase (name inferred). */
    static const char *s_name;
};
CHECK_SIZEOF(NpcNoControl, 0x14);

const char *NpcNoControl::s_name = "NpcNoControl";

NpcNoControl::~NpcNoControl() {}

void NpcNoControl::Initialize(Player::Control::Type::Id, const InitializeArgs &) {}

void NpcNoControl::Finalize(Player::Control::Type::Id) {}

void NpcNoControl::Update(float) {}

} // namespace

namespace Player {
namespace Npc {

Control::ControlBase *CreateNoControl(const boost::shared_ptr<PlayerBase> &player) {
    return new NpcNoControl(player);
}

} // namespace Npc
} // namespace Player
