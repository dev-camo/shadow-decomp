#ifndef GAME_GADGET_CASTLE_STRETCHGRASS_H
#define GAME_GADGET_CASTLE_STRETCHGRASS_H

#include "Game/Common/CharCommand.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Common/Target.h"
#include "Game/System/Render.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct RpClump;
struct RpDMorphAnimation;

namespace StretchGrass {

/* The gadget's parameters, in the order of the descriptor's table (names from the table's
 * strings). The constructor clears them before reading them from the owner. */
struct StretchGrassParams {
    StretchGrassParams() : level(0.0f), angle(0.0f), sec(0.0f), length(0.0f), charge(0.0f) {}

    /* 0x00 */ float level;  /* selects the launch speed */
    /* 0x04 */ float angle;  /* degrees: the launch direction is turned by it about the x axis */
    /* 0x08 */ float sec;    /* passed to the IgnoreInputCommand of the launch */
    /* 0x0C */ float length; /* the stretch at which the grass stops */
    /* 0x10 */ float charge; /* how long the grass stays stretched before it springs back */
};
CHECK_SIZEOF(StretchGrassParams, 0x14);

/* The moving part of the gadget (name inferred): CatchOrLaunchChar and the draw callback reach it
 * through pointers. Its constructor (0x8014D2EC) clears every member. */
struct StretchGrassState {
    StretchGrassState()
        : m_mode(MODE_NEW), m_stretch(0.0f), m_speed(0.0f), m_position(0.0f, 0.0f, 0.0f),
          m_rotation(0.0f, 0.0f, 0.0f), m_timer(0.0f), m_released(false) {}

    /* The values of m_mode (names inferred from the code that sets each value): MODE_NEW after
     * construction, MODE_WAITING for a character, MODE_STRETCHING with a character on it,
     * MODE_SPRINGING_BACK, MODE_SWINGING back and forth about its rest length and MODE_HOLDING at
     * full length. */
    enum Mode {
        MODE_NEW,
        MODE_WAITING,
        MODE_STRETCHING,
        MODE_SPRINGING_BACK,
        MODE_SWINGING,
        MODE_HOLDING
    };

    /* 0x00 */ Mode m_mode;
    /* 0x04 */ float m_stretch; /* scales the offset of the tip (by -50 along z) */
    /* 0x08 */ float m_speed;   /* the stretching speed */
    /* 0x0C */ Vector3 m_position;
    /* 0x18 */ Angle3 m_rotation; /* radians */
    /* 0x24 */ float m_timer;     /* counts the "charge" time down while the grass is held */
    /* The character that the grass caught is not on it any more (name inferred): the grass has
     * launched it or has received a LeaveCommand. A released grass stops holding and launches
     * nobody. */
    /* 0x28 */ bool m_released;
};
CHECK_SIZEOF_GC(StretchGrassState, 0x2C);

/* What OnDraw draws (names inferred). It is a record of its own because OnDraw forms its address in
 * the PS2 release (SLUS-21261, 0x323D5C) and reaches the members from there. */
struct StretchGrassModel {
    StretchGrassModel() : m_clump(0), m_clumpOne(0), m_animation(0), m_stretch(0.0f), m_state(0) {}

    /* 0x00 */ RpClump *m_clump;               /* JG0404STRETCH.DFF */
    /* 0x04 */ RpClump *m_clumpOne;            /* JG0404STRETCHONE.DFF */
    /* 0x08 */ RpDMorphAnimation *m_animation; /* JG0404STRETCH.DMA, handed to m_clump's atomics */
    /* 0x0C */ float m_stretch;                /* the stretch that OnDraw uses as morph weight */
    /* 0x10 */ StretchGrassState *m_state;     /* the gadget's own state */
};
CHECK_SIZEOF(StretchGrassModel, 0x14);

/* StretchGrass::SetStretchGrass (class name from RTTI; the gadget's descriptor is "NOBI_KUSA"): a
 * stretching grass. A character in its collision sphere is taken out of control and carried while
 * the grass stretches up to its "length"; the grass then holds for its "charge" time and springs
 * back, launching the character at a speed that the parameter "level" selects. The grass is drawn
 * through a draw layer: with the delta morph clump of JG0404STRETCH.DFF when it is the grass
 * selected globally (the one that last began carrying a character) and its model is stretched,
 * otherwise with the clump of JG0404STRETCHONE.DFF (behaviour inferred). Method names marked "(name
 * inferred)" and the member names are inferred. */
class SetStretchGrass : public Gadget {
  public:
    SetStretchGrass(Task *parent, SetAdapter *owner);
    virtual ~SetStretchGrass();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests JG0404STRETCH.DFF, JG0404STRETCHONE.DFF and JG0404STRETCH.DMA and clears
     * s_activeState (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads the position, the rotation and the parameters from the owner and copies the position
     * and the rotation to the character info (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Moves the target object to the character info's position (name inferred). */
    void UpdateTarget();
    /* The draw layer's callback: draws the grass when its bounding sphere is in view (name
     * inferred). */
    void OnDraw(RednerDrawArgs &args);
    /* The character info's command handler: a LeaveCommand sets the state's byte at 0x28 (name
     * inferred). */
    void OnCommand(CharCommand &command);

    static const char *s_name;

    /* 0x30 */ StretchGrassParams m_params;
    /* 0x44 */ StretchGrassState m_state;
    /* 0x70 */ boost::shared_ptr<GadgetCharInfo> m_charInfo; /* follows the tip of the grass */
    /* 0x78 */ StretchGrassModel m_model;
    /* 0x8C */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0x94 */ boost::shared_ptr<Target> m_target;
    /* 0x9C */ boost::shared_ptr<Render> m_layer;
    /* The point and the angles the character is carried at: 5 beyond the tip, facing back. */
    /* 0xA4 */ Vector3 m_launchPosition;
    /* 0xB0 */ Angle3 m_launchAngles;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF_GC(SetStretchGrass, 0xC0);
CHECK_SIZEOF_PS2(SetStretchGrass, 0xF0);

} // namespace StretchGrass

#endif
