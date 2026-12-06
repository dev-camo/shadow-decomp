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

/* Matching workaround: Factory::~Factory() is declared in include/Game/PlayerControl.h and defined
 * inline only in this translation unit. Measured alternative: defining virtual ~Factory() {} inline
 * in PlayerControl.h reproduces PlayerShadowControl.o but shifts compiler-generated @NNN labels in
 * six existing objects (NpcControlFlyType.o, PlayerControl.o, PlayerControlApproach.o,
 * PlayerControlBukuu.o, PlayerController.o, and fn_801F42C8.o); defining it out-of-line in this
 * file without inline prevents ShadowControl::~ShadowControl() from inlining it. Restriction: no
 * other translation unit may invoke Factory::~Factory() directly while the inline definition lives
 * here. Revisit when another Control::Factory subclass is decompiled or PlayerControl.h's
 * consumers are updated together. */
inline Factory::~Factory() {}

} // namespace Control

namespace Shadow {

class ShadowControl : public Control::Factory {
  public:
    /* Stores player for subsequent fn_800AECC8 calls. Controls that use m_player (such as
     * Control::Bukuu, which dereferences its player pointer during initialization) require player
     * to be non-null and live. */
    explicit ShadowControl(const boost::shared_ptr<PlayerBase> &player);
    virtual ~ShadowControl();
    /* Creates a control for id 0 (fn_8009F9FC), 1 (Control::Approach), or 5 (Control::Bukuu), and
     * returns an empty shared_ptr for any other id. Controls that use m_player require it to be
     * non-null and live. */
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
