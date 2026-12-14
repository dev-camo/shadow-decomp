/* Game/NpcControlNoControl.cpp (filename from RTTI
 * "@unnamed@NpcControlNoControl_cpp@::NpcNoControl"). A no-op Player::Control::ControlBase used
 * when an NPC has no active control. */
#include "Game/NpcControlNoControl.h"
#include "layout_check.h"

using Player::PlayerBase;
using Player::Control::ControlBase;
using Player::Control::InitializeArgs;

namespace {

/* NpcNoControl (class name from RTTI, with Player::Control::ControlBase as its only base): empty
 * control implementation with id 3 and name "NpcNoControl". */
class NpcNoControl : public ControlBase {
  public:
    NpcNoControl(const boost::shared_ptr<PlayerBase> &player) : ControlBase(player, s_name, 3) {}
    virtual ~NpcNoControl();
    virtual void fn_8009E1A4(int previousId, const InitializeArgs &args);
    virtual void fn_8009E17C(int nextId);
    virtual void Update(float dt);

    /* "NpcNoControl", passed to ControlBase (name inferred). */
    static const char *s_name;
};
CHECK_SIZEOF(NpcNoControl, 0x14);

const char *NpcNoControl::s_name = "NpcNoControl";

NpcNoControl::~NpcNoControl() {}

void NpcNoControl::fn_8009E1A4(int, const InitializeArgs &) {}

void NpcNoControl::fn_8009E17C(int) {}

void NpcNoControl::Update(float) {}

} // namespace

ControlBase *fn_8006D150(const boost::shared_ptr<PlayerBase> &player) {
    return new NpcNoControl(player);
}
