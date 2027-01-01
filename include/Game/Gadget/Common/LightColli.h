#ifndef GAME_GADGET_COMMON_LIGHTCOLLI_H
#define GAME_GADGET_COMMON_LIGHTCOLLI_H

#include <list>
#include <map>
#include <set>
#include "Game/Common/CharInfo.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/System/Singleton.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharCommand;
class LightColli;

/* LightColliMasterTask (class name from RTTI, with Task as its only base): the task that applies
 * the LIGHT_COLI gadgets to the characters inside them once a frame. The gadget type's first hook
 * creates it when the manager below has none, and the second hook marks it finished. */
class LightColliMasterTask : public Task {
  public:
    LightColliMasterTask(Task *parent) : Task(parent) {
        m_name = s_name;
    }
    /* For every character with a current light, passes the character's default light number to
     * CLIGHT::SetCurrentNumPlayer for player 0; then clears the manager's task pointer, its
     * three maps and its list of gadgets. */
    virtual ~LightColliMasterTask();
    /* See the comment at the definition. */
    virtual void Update(float dt);

    /* The class name the constructor stores in m_name (name inferred). */
    static const char *s_name;
};
CHECK_SIZEOF(LightColliMasterTask, 0x28);

/* The object shared by the LIGHT_COLI gadgets and their master task (class, member and function
 * names inferred; the class has no RTTI record). The one instance is reached through Singleton's
 * accessor; its constructor is at USA (GUPE8P) 0x801EEA70. The header has no inline function that
 * calls the accessor: in SystemModeManager.cpp, which first expands the accessor for this class,
 * its statics follow the order of the calls, which such a function would change. */
class LightColliManager : public Sonicteam::System::Singleton<LightColliManager> {
  public:
    LightColliManager();

    /* The light number last recorded for the character, or -1 when none was recorded. */
    int GetCurrentLight(boost::weak_ptr<CharInfo> character);
    void SetCurrentLight(boost::weak_ptr<CharInfo> character, int light);
    /* The light number the character returns to outside every gadget, or 0 when it has no
     * entry. */
    int GetDefaultLight(boost::weak_ptr<CharInfo> character);
    /* Stores light as the character's default light number. With -1, only gives a character
     * without an entry the default 0. */
    void SetDefaultLight(boost::weak_ptr<CharInfo> character, int light);
    /* Removes the character from the set of every SWITCH_ON gadget in the list. */
    void LeaveSwitches(boost::weak_ptr<CharInfo> character);

    /* 0x00 */ LightColliMasterTask *m_masterTask;
    /* Every LIGHT_COLI gadget, from its constructor to its destructor. */
    /* 0x04 */ std::list<LightColli *> m_colliders;
    /* The effect that follows each character, started by the gadget that selected it. */
    /* 0x10 */ std::map<boost::weak_ptr<CharInfo>, boost::weak_ptr<Effect::System::EffectElement> >
        m_effects;
    /* 0x20 */ std::map<boost::weak_ptr<CharInfo>, int> m_currentLights;
    /* 0x30 */ std::map<boost::weak_ptr<CharInfo>, int> m_defaultLights;
};
CHECK_SIZEOF(LightColliManager, 0x40);

/* LightColli (class name from RTTI, with Gadget as its base; the type name is "LIGHT_COLI"): a box,
 * sphere or cylinder that changes the light number of the characters that touch it and can attach
 * an effect to them. Only players are taken (CATEGORY_PLAYER and ID_PLAYER). Method names marked
 * "(name inferred)" and the member names are not original. */
class LightColli : public Gadget {
  public:
    /* The values of the "Type" parameter, named after the labels the parameter editor shows.
     * The editor offers 0 to 2; the code also handles 3, which has no label. */
    enum Type {
        TYPE_AREA = 0,       /* applies while the character is inside */
        TYPE_SWITCH_ON = 1,  /* applies from the touch until another switch is touched */
        TYPE_SWITCH_OFF = 2, /* takes the character out of every SWITCH_ON gadget */
        /* As TYPE_AREA; when it is the first gadget found for a character, its light is the
         * character's default light. */
        TYPE_3 = 3
    };

    /* The values of the "Shape" parameter, named after the editor's labels. */
    enum Shape { SHAPE_BOX = 0, SHAPE_SPHERE = 1, SHAPE_CYLINDER = 2, SHAPE_COUNT = 3 };

    /* The owner's parameter block, in the order of the type's parameter table. */
    struct Params {
        /* 0x00 */ s32 type;
        /* 0x04 */ s32 shape;
        /* 0x08 */ s32 lightFlag;
        /* 0x0C */ s32 lightNumber;
        /* 0x10 */ s32 effectFlag;
        /* 0x14 */ s32 effectNumber;
        /* 0x18 */ float scaleX; /* the radius of a sphere or cylinder */
        /* 0x1C */ float scaleY;
        /* 0x20 */ float scaleZ; /* the length of a cylinder */
    };

    /* The character info (CreateGadgetCharInfo) and its command unit are used at once without a
     * null test, so both allocations must succeed. */
    LightColli(Task *parent, SetAdapter *owner);
    virtual ~LightColli();
    /* Collects the characters that the collision object touches (see the comment at the
     * definition). The hit list is read through m_charCollision and its collision object without a
     * null test, so CreateCollision must have created it with a live collision object: the "Shape"
     * parameter must be one of the three shapes. */
    virtual void UpdateBody(float dt);
    /* When m_charCollision is not null, calls the collision object's SetDebugColor and then
     * m_charCollision's DrawDebug (see the comment at the definition). */
    virtual void UpdateDebug(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);
    /* As Gadget::IsFinished, except that a SWITCH_ON gadget with characters in its set does not
     * test IsOutOfRange. */
    virtual bool IsFinished();

    /* The handler of the character info's command unit; it does nothing (name inferred). */
    void OnCommand(CharCommand &command);
    /* Reads the owner's position, rotation and parameters and rebuilds m_matrix from the
     * position and rotation (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Creates the collision object of the "Shape" parameter and wraps it in m_charCollision (name
     * inferred); any other shape leaves m_charCollision as it is. */
    void CreateCollision();

    /* Descriptor hooks (names inferred): Initialize creates LightColliMasterTask when absent,
     * Finalize finishes it, and Create spawns the gadget under the Gadget root. */
    static void Initialize();
    static void Finalize();
    static void Create(SetAdapter *owner);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ Params m_params;
    /* The characters the gadget applies to. */
    /* 0x5C */ std::set<boost::weak_ptr<CharInfo> > m_inside;
    /* The effect the master task started from this gadget. */
    /* 0x68 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* The gadget's placement, which the effect follows. */
    /* 0x70 */ Matrix34 m_matrix;
    /* 0xA0 */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
};
CHECK_SIZEOF(LightColli::Params, 0x24);
CHECK_SIZEOF_GC(LightColli, 0xA8);
CHECK_SIZEOF_PS2(LightColli, 0xC0);

#endif
