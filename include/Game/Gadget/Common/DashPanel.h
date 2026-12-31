#ifndef GAME_GADGET_COMMON_DASHPANEL_H
#define GAME_GADGET_COMMON_DASHPANEL_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Gadget/GadgetUtility.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace DashPanel {

/* The gadget parameters in the order of the descriptor's table. */
struct DashPanelParams {
    DashPanelParams() : level(0.0f), noControlTime(0.0f) {}

    /* 0x0 */ float level;         /* 0 to 15: selects the speed and the push factor */
    /* 0x4 */ float noControlTime; /* seconds, passed with the push command */
};
CHECK_SIZEOF(DashPanelParams, 0x8);

/* DashPanel::DashPanel (class name from RTTI; the gadget's descriptor is "DASHPANEL"): a panel
 * that, when a character touches the "col" node of its model, sends the character commands that
 * cancel its behaviour, clear its velocity, set it 5 units above the panel, turn it along the
 * panel and launch it along the panel's direction with a speed and a push that the level selects
 * (behaviour inferred). Member and method names are inferred. */
class DashPanel : public Gadget {
  public:
    DashPanel(Task *parent, SetAdapter *owner);
    virtual ~DashPanel();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests DASHPANEL.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads the position, rotation and parameters from the owner (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info with its rotation about the y, x and z axes (name
     * inferred). */
    void UpdateModelMatrix();
    /* The model's collision callback: launches the players and NPCs that touch the panel
     * (LaunchChar; name inferred). */
    void OnCollision(ColliDetectArgs &args);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetUtility::Watcher> m_watcher;
    /* 0x48 */ DashPanelParams m_params;
};
CHECK_SIZEOF(DashPanel, 0x50);

} // namespace DashPanel

#endif
