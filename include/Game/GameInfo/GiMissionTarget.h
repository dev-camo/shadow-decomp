#ifndef GAME_GAMEINFO_GIMISSIONTARGET_H
#define GAME_GAMEINFO_GIMISSIONTARGET_H

#include "Game/Mission/MissionType.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The implementation object, defined in the target's file (class name from the RTTI name of its
 * draw callback's binder). */
class GiMissionTargetImpl;

/* GiMissionTarget (class name from the RTTI names of boost::checked_deleter<GiMissionTarget> and of
 * the shared_ptr counter that deletes it): the mission target marker that the gadgets and enemies
 * of a mission show over themselves, the model common/mtargetr.dff (dark mission) or
 * common/mtargetb.dff (hero mission) drawn facing the camera while its mission is selected. It owns
 * an implementation object; IsVisible, SetVisible, SetPosition and SetFarDistance access that
 * object. The scoped_ptr member follows from the member destructor's call to checked_delete (USA
 * (GUPE8P) 0x802B4604). In the North American Xbox release IsVisible (0x2878F0), SetVisible
 * (0x287900), SetPosition (0x287910) and SetFarDistance (0x287930) use thiscall, whereas Create
 * (0x287FE0), LoadModel (0x287810) and UnloadModels (0x2878A0) use cdecl (static-member placement
 * for the last three and all method names are inferred). Unchecked contract: the implementation's
 * allocation succeeded; the constructor stores its result without a check, and IsVisible,
 * SetVisible, SetPosition and SetFarDistance dereference it (private GetImpl only returns the
 * stored pointer). */
class GiMissionTarget {
  public:
    /* How the model stands. The draw callback turns the model's up axis downwards for
     * ORIENTATION_UPSIDE_DOWN, which the escape plane and the mother ship use for their markers
     * below them (names inferred). */
    enum Orientation { ORIENTATION_UPRIGHT, ORIENTATION_UPSIDE_DOWN };

    /* Requires a live RenderLevelManager::Instance() and a layer from CreateRender for the draw
     * callback. missionType is Mission::Type::Dark or Mission::Type::Hero (Create creates no
     * other). */
    GiMissionTarget(Mission::Type::Id missionType, Orientation orientation);
    ~GiMissionTarget();

    /* Returns the visibility flag that SetVisible sets (the draw callback's other conditions can
     * still keep a visible target from being drawn). */
    bool IsVisible() const;
    /* Sets whether the target is drawn (false until set) and returns the previous value. */
    bool SetVisible(bool visible);
    /* Sets the position that the target is drawn at (const reference inferred, matching
     * GiHPGaugeEnemy::SetPosition). Unchecked contract: the position is set before the target is
     * first drawn while visible; until then it is the uninitialised Vector3 of the constructor
     * (some users, such as ElecBomb, make the target visible before setting it). */
    void SetPosition(const Vector3 &position);
    /* Sets the depth beyond which the target is not drawn (200.0 until set; name inferred from the
     * draw callback's test). */
    void SetFarDistance(float farDistance);

    /* Returns a new target for the dark or the hero mission and an empty pointer for any other
     * (argument names inferred from the constructor). */
    static boost::shared_ptr<GiMissionTarget> Create(Mission::Type::Id missionType,
                                                     Orientation orientation);
    /* Loads the shared model of the dark or the hero mission from its file (through
     * RsPathnameCreate); the normal mission has none. Unchecked contract: a model already loaded
     * for that mission is not released first. */
    static void LoadModel(Mission::Type::Id missionType);
    /* Releases the two shared models: each one that is in a world is removed from it first. */
    static void UnloadModels();

    /* 0x0 */ boost::scoped_ptr<GiMissionTargetImpl> m_impl;

  private:
    /* Returns m_impl.get() (USA (GUPE8P) 0x802B4490; name, const qualifier and private member
     * form inferred from its callers IsVisible, SetVisible and SetFarDistance and its placement
     * ahead of SetFarDistance in both the GameCube releases and the North American PlayStation 2
     * release (SLUS-21261, 0x594FC0)). */
    GiMissionTargetImpl *GetImpl() const;
};
CHECK_SIZEOF(GiMissionTarget, 0x4);

#endif
