#ifndef GAME_EVENT_TPJSEVENTACTIONDATA_H
#define GAME_EVENT_TPJSEVENTACTIONDATA_H

#include "Game/Math/Geometry.h"
#include "layout_check.h"
#include "rw/rwcore.h"

class TPjsEventActionScene;

/* TPjsEventActionData (class name from RTTI): the state that the event manager, its scenes and
 * their parts share. TPjsEventActionManager and TPjsEventActionScene derive from it. Their RTTI
 * base lists give it offset 0, the same as Task, so it has no data members of its own and no
 * virtual functions. In the North American Xbox release this base stands at 0x28 of the manager,
 * behind Task, and the manager's constructor passes that address to Reset (0x229141), which makes
 * the function a member of this class. That the objects below are its static members is inferred
 * from the small file which they share with that function; their names are inferred from their
 * uses. */
class TPjsEventActionData {
  public:
    /* Sets the event and scene numbers to -1 and clears the frame, the scene slots, the base
     * position and s_isLoading (USA (GUPE8P) 0x80172EE8). */
    void Reset();

    /* The number of the running event, as in event/event%04d.scr, and of its running scene (0 is
     * scene A). The scene's number is -1 until the first scene starts. */
    static int s_eventId;
    static int s_sceneId;
    /* The time of the event in frames, over all its scenes: 30 for each second while s_isHalfRate
     * is set, otherwise 60. The North American Xbox release shows it as "Total Flame", behind the
     * running scene's TPjsEventActionScene::m_subFrame (0x22B474, 0x22B4B7). */
    static float s_totalFrame;
    /* The running scene, in the slot that TPjsEventActionManager::m_slot names, and the next one
     * in the other slot. */
    static TPjsEventActionScene *s_scenes[2];
    /* Where the event takes place (PjsEventCenter::Update chooses it). The type RwV3d, also of
     * s_cutCenter, is inferred: that function copies and adds the vectors member by member, and the
     * event actors pass this one to RwFrameTranslate as a translation. */
    static RwV3d s_basePosition;
    /* Set from the request of a scene's archive until that archive is released; another scene does
     * not start to load meanwhile. */
    static bool s_isLoading;
    /* Set while a manager runs, which makes the game run at half the frame rate. */
    static bool s_isHalfRate;
    /* The center of the running cut (PjsEventCenter), relative to the place of the event. */
    static RwV3d s_cutCenter;
    /* The sum of the two positions, to which the motions of the running cut are relative. The North
     * American Xbox release calls it "Total Center" (0x22C241). It is a Vector3 because the event
     * actors pass it to stMtnSetPositionAndRotation as a motion position; that class's empty
     * default constructor also gives the file the empty static initializer that the original
     * registers in .ctors. */
    static Vector3 s_totalCenter;
    /* The number of the running cut, which stands behind "_CT" in the names of the motions' files.
     * The manager sets it to -1 at the end of the event. */
    static int s_cut;
    /* Set for events below 950: their frame stays one frame before the end of the scene's camera
     * motion instead of reaching it. */
    static bool s_holdsLastFrame;
    /* The horizontal and the vertical view angle of the event's camera in degrees. */
    static float s_viewAngles[2];
};
/* An empty class has size 1 on its own; as a base class it takes no room. */
CHECK_SIZEOF(TPjsEventActionData, 0x1);

#endif
