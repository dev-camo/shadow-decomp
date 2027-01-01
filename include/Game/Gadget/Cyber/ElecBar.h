#ifndef GAME_GADGET_CYBER_ELECBAR_H
#define GAME_GADGET_CYBER_ELECBAR_H

#include <set>
#include "Game/Common/CharCommand.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class ElecBar;

/* The gadget parameters in the order of the descriptor's table (names from the table's strings; the
 * name of the first entry is empty, and its values have labels that begin with "type"). */
struct ElecBarParams {
    /* The values of type, named after the labels "type< Vertical   >" and "type< Horizontal >": the
     * bars move by "offset", up or along -z. */
    enum Type { TYPE_VERTICAL = 0, TYPE_HORIZONTAL = 1 };

    /* 0x00 */ Type type;
    /* 0x04 */ float scale;
    /* 0x08 */ float offset;
    /* 0x0C */ float movingSecond;
    /* 0x10 */ float hidingSecond;
    /* 0x14 */ float appearingRatio;
    /* 0x18 */ float synchronize;
    /* 0x1C */ s32 numberOfBars;
};
CHECK_SIZEOF(ElecBarParams, 0x20);

/* ElecBarSub (class name from the RTTI of its boost::bind callbacks): one electric bar of an
 * ElecBar gadget: a BAR.BIN model, a character info whose command handler is OnCommand, a collision
 * object whose collision callback is OnCollision, and a line between the bar's ends. Each update
 * the bar takes its place in the gadget's cycle of m_period seconds, shifted by its phase and the
 * "synchronize" parameter: it fades in its materials while it moves out during the first part of
 * "moving second", stays lit while it moves on, fades out near the end of the move (when the
 * distance still to go is within "offset" times the appearing ratio, so only for a positive offset)
 * and hides for "hiding second". Hiding disables the callbacks of m_charCollision until the bar is
 * lit again; the collision object itself keeps being placed every update (behaviour inferred).
 * Method and member names are inferred. */
class ElecBarSub {
  public:
    /* The values of m_state (names inferred). */
    enum State {
        STATE_APPEARING = 0, /* fading in */
        STATE_LIT = 1,
        STATE_HIDDEN = 2,
        STATE_NONE = 3 /* until the first update */
    };

    ElecBarSub(ElecBar *parent);
    ~ElecBarSub();

    /* Advances the bar's cycle and updates its materials, collision object and placement (name
     * inferred). */
    void Update(float dt);
    /* Copies the gadget's position and rotation into the character info (name inferred). */
    void CopyFromParent();
    /* Places the model, the line and the collision object at the character info, moved by m_offset
     * up or back by the gadget's type and scaled by "scale" along x (name inferred). */
    void UpdateModelMatrix();
    /* The character info's command handler: a RideCommand stores its rider in m_rider, a
     * LeaveCommand releases it (name inferred). */
    void OnCommand(CharCommand &command);
    /* The collision callback: for each player that touches the bar calls SendTouchLine with the
     * bar's character info and line (name inferred). */
    void OnCollision(ColliDetectArgs &args);

    /* 0x00 */ ElecBar *m_parent;
    /* 0x04 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x0C */ GadgetModelInfo *m_model;
    /* 0x10 */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
    /* The line between the bar's ends. */
    /* 0x18 */ boost::shared_ptr<Sonicteam::System::Geometry::Line> m_line;
    /* 0x20 */ boost::weak_ptr<CharInfo> m_rider; /* from the last RideCommand */
    /* 0x28 */ State m_state;
    /* 0x2C */ float m_offset; /* the distance the bar has moved */
    /* 0x30 */ float m_time;   /* the time in the gadget's cycle */
    /* 0x34 */ float m_phase;  /* the bar's share of the cycle: its index / "number of bars" */

  private:
    ElecBarSub(const ElecBarSub &);
    ElecBarSub &operator=(const ElecBarSub &);
};
CHECK_SIZEOF(ElecBarSub, 0x38);

/* ElecBar (class name from RTTI; the gadget's descriptor is "ELEC_BAR"): a row of "number of bars"
 * electric bars (ElecBarSub) that move out by "offset" in "moving second" and hide for "hiding
 * second", in turn (behaviour inferred). Method and member names are inferred. */
class ElecBar : public Gadget {
  public:
    ElecBar(Task *parent, SetAdapter *owner);
    virtual ~ElecBar();
    virtual void UpdateBody(float dt);
    virtual void UpdateDebug(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests BAR.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position, rotation and parameters and derives the bar timing from the
     * parameters (name inferred). */
    void ReadOwner(SetAdapter *owner) {
        owner->GetPosition(&m_position);
        owner->GetRotation(&m_rotation);
        owner->GetParams(&m_params, sizeof(m_params));
        if (m_params.movingSecond != 0.0f) {
            m_speed = m_params.offset / m_params.movingSecond;
        } else {
            m_speed = 0.0f;
        }
        m_fadeTime = m_params.movingSecond * m_params.appearingRatio;
        m_period = m_params.movingSecond + m_params.hidingSecond;
    }
    /* Creates m_barCount bars with the phases 0, 1 / "number of bars", ... (name inferred). */
    void CreateBars();
    /* Deletes the bars and empties the set (name inferred). */
    void DestroyBars();

    static const char *s_name;

    /* 0x30 */ ElecBarParams m_params;
    /* 0x50 */ std::set<ElecBarSub *> m_bars;
    /* 0x5C */ float m_fadeTime; /* "moving second" times "appearing ratio" */
    /* 0x60 */ float m_speed;    /* "offset" / "moving second", or 0 */
    /* 0x64 */ float m_period;   /* "moving second" plus "hiding second" */
    /* 0x68 */ s32 m_barCount;   /* the number of bars created */
    /* 0x6C */ Vector3 m_position;
    /* 0x78 */ Angle3 m_rotation;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF_GC(ElecBar, 0x88);
CHECK_SIZEOF_PS2(ElecBar, 0x90);

#endif
