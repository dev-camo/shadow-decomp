#ifndef GAME_GADGET_CYBER_ELECFAN_H
#define GAME_GADGET_CYBER_ELECFAN_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/System/BitSet.h"
#include "Game/System/Render.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

struct RpClump;

/* The gadget parameters in the order of the descriptor's table (names from that table). */
struct ElecFanParams {
    /* 0x0 */ float height;
    /* 0x4 */ float radius;
    /* 0x8 */ float power;
};
CHECK_SIZEOF(ElecFanParams, 0xC);

/* Class name from RTTI; member names and method names marked "(name inferred)" are inferred. */
class ElecFan : public Gadget {
  public:
    /* m_flags bits (names inferred from UpdateBody and BlowCharacter). */
    enum Flag {
        /* Cleared each UpdateBody and set when BlowCharacter blows a character. */
        FLAG_BLOWING = 0,
        /* Set while the fan runs (its switch is on, or it has no com id). */
        FLAG_RUNNING = 2
    };

    ElecFan(Task *parent, SetAdapter *owner);
    virtual ~ElecFan();
    virtual void UpdateBody(float dt);
    /* Draws the range of the fan as a debug cylinder (behaviour inferred). */
    virtual void UpdateDebug(float);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Allocates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests DE0403DENSIRYUU.DFF (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position, com id and parameters (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Pushes the nearest character info upwards while it is inside the range (name inferred). */
    void BlowCharacter();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::weak_ptr<CharInfo> m_target; /* the character info being blown */
    /* 0x40 */ ElecFanParams m_params;
    /* 0x4C */ u8 m_comId;
    /* 0x50 */ BitSet32 m_flags; /* Flag bits (hides Task::m_flags) */
    /* Unclassified storage in the original 0x58-byte allocation; no accesses are identified. */
    /* 0x54 */ unsigned char field_0x54[4];
};
CHECK_SIZEOF(ElecFan, 0x58);

/* Class name from RTTI: the short-lived task that the fan starts each frame while it runs. Through
 * the callback it hands to a draw layer, it draws the clump of DE0403DENSIRYUU.DFF rising from a
 * point on the fan's rim and fading out, and it marks itself finished once its timer reaches
 * 0.333333 (behaviour inferred). */
class ElecFanDraw : public Task {
  public:
    ElecFanDraw(Task *parent, Vector3 position, float angle, float radius, float halfHeight);
    virtual ~ElecFanDraw();
    virtual void Update(float dt);

    /* The draw layer's callback (name inferred). */
    void OnDraw(RednerDrawArgs &args);

    static const char *s_name;

    /* 0x28 */ boost::shared_ptr<Render> m_layer;
    /* 0x30 */ RpClump *m_clump;
    /* 0x34 */ float m_timer;
    /* 0x38 */ float m_radius;     /* the fan's radius */
    /* 0x3C */ float m_halfHeight; /* half the fan's height */
    /* 0x40 */ float m_boundRadius;
    /* 0x44 */ Vector3 m_position;
    /* 0x50 */ float m_angle; /* radians about the y axis */
    /* Unclassified storage in the original 0x58-byte allocation; no accesses are identified. */
    /* 0x54 */ unsigned char field_0x54[4];
};
CHECK_SIZEOF(ElecFanDraw, 0x58);

#endif
