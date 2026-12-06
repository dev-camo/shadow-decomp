/* Player::Shadow::ShadowControl (class name from RTTI, with Player::Control::Factory as its only
 * base). File name, constructor/destructor, and Create names are inferred. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/PlayerBase.h"
#include "Game/PlayerControl.h"
#include "Game/PlayerControlApproach.h"
#include "Game/PlayerControlBukuu.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

extern "C" {
/* Default control factory for id 0 (defined in Game/PlayerControlDefault; signature inferred). */
Player::Control::ControlBase *fn_8009F9FC(const boost::shared_ptr<Player::PlayerBase> &player);
}

namespace Player {
namespace Control {

/* Defined inline here rather than in PlayerControl.h so ShadowControl::~ShadowControl inlines it
 * and emits the weak out-of-line copy without shifting compiler-generated @NNN labels in other
 * units that include PlayerControl.h. */
inline Factory::~Factory() {}

} // namespace Control

namespace Shadow {

class ShadowControl : public Control::Factory {
  public:
    explicit ShadowControl(const boost::shared_ptr<PlayerBase> &player);
    virtual ~ShadowControl();
    virtual boost::shared_ptr<Control::ControlBase> fn_800AECC8(int id);

    static boost::shared_ptr<ShadowControl> Create(const boost::shared_ptr<PlayerBase> &player);

    /* 0x04 */ boost::shared_ptr<PlayerBase> m_player;
};
CHECK_SIZEOF(ShadowControl, 0xC);

ShadowControl::ShadowControl(const boost::shared_ptr<PlayerBase> &player) : m_player(player) {}

ShadowControl::~ShadowControl() {}

boost::shared_ptr<Control::ControlBase> ShadowControl::fn_800AECC8(int id) {
    boost::shared_ptr<Control::ControlBase> result;
    switch (id) {
    case 0:
        result = boost::shared_ptr<Control::ControlBase>(fn_8009F9FC(m_player));
        break;
    case 1:
        result = boost::shared_ptr<Control::ControlBase>(Control::Approach::Create(m_player));
        break;
    case 5:
        result = boost::shared_ptr<Control::ControlBase>(Control::Bukuu::Create(m_player));
        break;
    }
    return result;
}

boost::shared_ptr<ShadowControl>
ShadowControl::Create(const boost::shared_ptr<PlayerBase> &player) {
    return boost::shared_ptr<ShadowControl>(new ShadowControl(player));
}

} // namespace Shadow
} // namespace Player
