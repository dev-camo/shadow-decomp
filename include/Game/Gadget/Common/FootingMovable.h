#ifndef GAME_GADGET_COMMON_FOOTINGMOVABLE_H
#define GAME_GADGET_COMMON_FOOTINGMOVABLE_H

#include "Game/Gadget/Gadget.h"
#include "Game/Common/CharCommand.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Path/PathCtrl.h"
#include "Game/System/BitSet.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace FootingMovable {

/* The gadget's parameters, in the order of the descriptor's table (names from its strings). The
 * constructor stores 0 in all of them. The meaning of "spd", "acc", "pos" and the three params
 * depends on "type" (see the labels at the end of FootingMovable.cpp and the class comment). */
struct FootingMovableParams {
    FootingMovableParams()
        : model(0), type(0), spd(0.0f), acc(0.0f), pause(0.0f), pos(0.0f), param0(0.0f),
          param1(0.0f), param2(0.0f), pauseDamage(0.0f) {}

    /* 0x00 */ s32 model;
    /* 0x04 */ s32 type; /* FootingMovable::Type */
    /* 0x08 */ float spd;
    /* 0x0C */ float acc;
    /* 0x10 */ float pause;       /* "pause(sec)" for TYPE_NORMAL_PAUSE */
    /* 0x14 */ float pos;         /* "Init Pos(0.0-1.0)" for the two sync types */
    /* 0x18 */ float param0;      /* "X" or "path id" */
    /* 0x1C */ float param1;      /* "Y" */
    /* 0x20 */ float param2;      /* "Z" */
    /* 0x24 */ float pauseDamage; /* "pause damage" */
};
CHECK_SIZEOF(FootingMovableParams, 0x28);

/* FootingMovable::FootingMovable (class name from RTTI; the gadget's descriptor is "MOVE_FOOTING"):
 * a footing of FOOTINGMOVABLE.BIN that moves by its "type" (behaviour inferred):
 * - TYPE_NORMAL, TYPE_NORMAL_SYNC and TYPE_NORMAL_PAUSE place it on the line from its start to the
 *   start plus the offset (X, Y, Z), at half the offset's length times 1 - cos of an angle in
 *   degrees: at the start for 0 and 360, at the offset for 180. The direction (for the first two
 *   computed as (start + offset) - start) goes through Vector3::Normalized, which returns the zero
 *   vector for a length below 1e-6; such a footing stays at its start at every angle. TYPE_NORMAL
 *   adds "acc" to the angle at every update, TYPE_NORMAL_SYNC derives it from a sync time,
 *   TYPE_NORMAL_PAUSE adds dt * 20 * "acc" and pauses at 180 and 360.
 * - TYPE_PATH and TYPE_PATH_SYNC place it along the path "path id" (AdvanceAlongPath) at the same
 *   half cosine of half the value GetLength returns for the path (its length, inferred).
 *   TYPE_LOOP_PATH places it along the path at a distance that grows by "acc" * dt per update and
 *   loses the value GetLength returns whenever AdvanceAlongPath reports the end.
 * - TYPE_ONE_WAY places it at the start plus a fraction of the offset. The fraction starts at 0;
 *   every update adds 0.001 * "spd" * dt to it and sets it to 1 when it is then above 1 (there is
 *   no lower limit). With "spd" 0, the default, the footing stays at its start.
 * For TYPE_NORMAL and TYPE_PATH, "spd" only sets the start: their start states (TYPE_PATH's once
 * SelectPathByNumber finds the path) set the angle to g_gameState.clock.stageFrameCount modulo the
 * rounded "spd", or to 0 unless "spd" >= 0.5 (so also for NaN) (purpose unknown). TYPE_ONE_WAY
 * waits for the switch of its com id, TYPE_NORMAL and TYPE_NORMAL_PAUSE do when the id is > 0.
 * While "pause damage" is > 0, some attacks on the model's attack object stop it for that many
 * seconds (OnDamage). Only ResetFromOwner installs that damage callback (after a change of the
 * "model" parameter); the constructor never does, so a gadget that is only constructed ignores
 * attacks. Method, member and constant names are inferred, and so are the parameters' pointer,
 * reference and const spellings. */
class FootingMovable : public Gadget {
  public:
    /* The values of the "type" parameter, named after the table's labels: "normal", "path", "loop
     * path", "one way", "normal(sync)", "path(sync)" and "normal(pause)". */
    enum Type {
        TYPE_NORMAL = 0,
        TYPE_PATH = 1,
        TYPE_LOOP_PATH = 2,
        TYPE_ONE_WAY = 3,
        TYPE_NORMAL_SYNC = 4,
        TYPE_PATH_SYNC = 5,
        TYPE_NORMAL_PAUSE = 6,
        TYPE_COUNT = 7
    };

    /* The values of m_state (names inferred from what each state does). STATE_WAIT_SWITCH and
     * STATE_DAMAGE_PAUSE serve several types; the others belong to the type in their name. */
    enum State {
        STATE_WAIT_SWITCH = 0, /* until the com id's switch reports 1 */
        STATE_NORMAL_START = 1,
        STATE_PATH_START = 2,
        STATE_LOOP_PATH_START = 3,
        STATE_NORMAL = 4,
        STATE_PATH = 5,
        STATE_LOOP_PATH = 6,
        STATE_DAMAGE_PAUSE = 7, /* stopped by an attack for "pause damage" seconds */
        STATE_ONE_WAY = 9,
        STATE_NORMAL_SYNC_START = 10,
        STATE_NORMAL_SYNC = 11,
        STATE_PATH_SYNC_START = 12,
        STATE_PATH_SYNC = 13,
        STATE_NORMAL_PAUSE_START = 14,
        STATE_NORMAL_PAUSE = 15
    };

    /* The bits of m_flags (names inferred from their set and clear points). ReadOwner clears all
     * of them, FLAG_SOUND and FLAG_SOUND_START included. */
    enum Flag {
        /* Set by ReadOwner when "pause damage" is > 0 (otherwise cleared) and when a damage pause
         * ends; cleared when an attack starts one. OnDamage acts only while it is set. */
        FLAG_DAMAGE_PAUSE = 0,
        /* Set by MovePause when the angle passes 180 (with FLAG_TO_END) or 360 (with
         * FLAG_TO_START), together with m_timer = "pause". While it is set, STATE_NORMAL_PAUSE
         * counts m_timer down by dt instead of moving and clears it once m_timer is <= 0. */
        FLAG_PAUSE = 1,
        /* Set by STATE_NORMAL_PAUSE_START (after its first MovePause) and by MovePause when the
         * angle passes 360; cleared by MovePause when the angle passes 180. */
        FLAG_TO_END = 2,
        /* Set by MovePause when the angle passes 180, cleared when it passes 360. */
        FLAG_TO_START = 3,
        /* Set by the constructor when the model's data has a sound with the id of the model; the
         * sound update runs only while it is set. */
        FLAG_SOUND = 4,
        /* Set with FLAG_SOUND; the first sound update clears it instead of comparing positions. */
        FLAG_SOUND_START = 5
    };

    /* Builds the character info with its command unit and handler (OnCommand), reads the owner,
     * loads the model, selects the "model" entry (CreateModel) and attaches the character info to
     * the part with that id (EnableCollisionSetting). Clears FLAG_SOUND and FLAG_SOUND_START; when
     * the model's data has a sound with that id, keeps it as m_moveSound and sets both flags. */
    FootingMovable(Task *parent, SetAdapter *owner);
    /* Stops m_sound. */
    virtual ~FootingMovable();
    /* Advances the model and the particle control by dt when they exist, runs the state, then the
     * sound update (UpdateSound). */
    virtual void UpdateBody(float dt);
    /* Rereads the owner; without a model it returns there. When the "model" parameter differs from
     * m_modelIndex, it clamps the parameter to the model's entry count (first to at least 0, then
     * to at most GetModelCount() - 1, so -1 when there are none) as the new m_modelIndex, releases
     * the particle control, calls the model's DisableAllCollisionSettings and DeleteAllModels,
     * selects the entry and attaches the character info to its part as the constructor does, binds
     * OnDamage to the part's attack object (GadgetModelInfo::CreateAttack) only when that still
     * exists, and writes the clamped value back to the owner (SetAdapter::SetParams). Then it
     * places the model, queues a debug line from the character info's position to that position
     * plus (param0, param1, param2) and calls the model's DrawDebug. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root when its allocation succeeds. */
    static void Create(SetAdapter *owner);
    /* Requests FOOTINGMOVABLE.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position and rotation (converted to radians) into the character info, its
     * parameters into m_params only when their size is sizeof(FootingMovableParams), 0x28
     * (SetAdapter::GetParams), and its com id into m_comId (SetAdapter::GetComId). Clears m_angle,
     * all flags and the particle control, sets FLAG_DAMAGE_PAUSE by "pause damage" and picks the
     * first state by "type" (STATE_WAIT_SWITCH for TYPE_ONE_WAY and unknown values, and for
     * TYPE_NORMAL and TYPE_NORMAL_PAUSE when the com id is > 0). Keeps the position in m_start,
     * sets m_angleOffset to 180 - 180 * "pos" and m_syncTime to 0. */
    void ReadOwner(SetAdapter *owner);
    /* When there is a model, places it at the character info's position, turned by its
     * rotation. */
    void UpdateModelMatrix();
    /* When there is no particle control but a model, attempts to create one
     * (CreateGadgetParticleCtrl returns an empty pointer when its allocation fails) and passes a
     * weak pointer to it, possibly empty, to the model's parts (GadgetModelInfo::ForAllParts with
     * GadgetUtility::AddPartToParticleCtrl); then calls its PlayRefExternal(-1) when there is
     * one. */
    void SetupParticleCtrl();
    /* The character info's command handler: a SetTransparentCommand with m_enable set passes
     * m_alpha to the model's SetOpacity and, for up to 16 ranges of the selected model entry's
     * collision object (when it still exists), keeps each GetRangeFlags word in m_rangeFlags and
     * stores it back with bit 0x100 set; with m_enable clear it calls the model's ResetOpacity and
     * stores the kept words back. Both need a model. Every command is marked as received. */
    void OnCommand(CharCommand &command);
    /* The damage callback of the model entry: while FLAG_DAMAGE_PAUSE is set, a bullet or a laser
     * enters STATE_DAMAGE_PAUSE for "pause damage" seconds (keeping the state in m_resumeState),
     * clears FLAG_DAMAGE_PAUSE and gets ATTACK_RESULT_DAMAGED. Every other attack is blocked. Only
     * ResetFromOwner binds it (after a change of the "model" parameter); the constructor never
     * does, so a gadget that is only constructed ignores attacks. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* While FLAG_SOUND is set: the first call (FLAG_SOUND_START) stops m_sound, keeps the position
     * and clears FLAG_SOUND_START. Later calls set the character info's velocity to the zero vector
     * when IsNearZero accepts dt as 0, otherwise to the movement since the last call divided by dt.
     * When its length is above 0.5, they request m_moveSound on the character info's position
     * (PlayLoopFollowingByTable) into m_sound unless it has an owner; otherwise they stop m_sound
     * when it has one. Then they keep the position. */
    void UpdateSound(float dt);

    /* The states' updates (see State); each takes the update's time step. */
    void UpdateWaitSwitch(float dt);
    void UpdateNormalStart(float dt);
    void UpdatePathStart(float dt);
    void UpdateLoopPathStart(float dt);
    void UpdateNormal(float dt);
    void UpdatePath(float dt);
    void UpdateLoopPath(float dt);
    void UpdateOneWay(float dt);
    void UpdateNormalSyncStart(float dt);
    void UpdateNormalSync(float dt);
    void UpdatePathSyncStart(float dt);
    void UpdatePathSync(float dt);
    void UpdateNormalPauseStart(float dt);
    void UpdateNormalPause(float dt);
    /* Sets m_angle to 0.05 * ("spd" * (20 * time)) + m_angleOffset and places the character info
     * on the line from m_start to m_start + (param0, param1, param2) for it (see the class
     * comment). */
    void MoveNormalSync(float time);
    /* Adds dt * (20 * "acc") to m_angle. When the angle is then above 180 with FLAG_TO_END set,
     * or above 360 with FLAG_TO_START set, it sets the angle to 180 or 0, swaps the two flags,
     * sets FLAG_PAUSE and sets m_timer to "pause". Then it places the character info on the line
     * from m_start to m_start + (param0, param1, param2) for the angle. */
    void MovePause(float dt);

    static const char *s_name;

    /* 0x30 */ s32 m_type;       /* "type" as ReadOwner read it (Type) */
    /* 0x34 */ s32 m_modelIndex; /* the model entry in use */
    /* 0x38 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x40 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x48 */ FootingMovableParams m_params;
    /* 0x70 */ State m_state;
    /* 0x74 */ State m_resumeState; /* the state a damage pause returns to */
    /* 0x78 */ float m_angleOffset; /* 180 - 180 * "pos" (degrees) */
    /* The angle in degrees (normal and path types), the distance along the path (loop path) or
     * the fraction of the offset (one way). */
    /* 0x7C */ float m_angle;
    /* 0x80 */ float m_timer; /* the remaining pause, in seconds */
    /* 0x84 */ SonicteamUSA::System::PathCtrl m_path;
    /* 0xDC */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0xE4 */ Vector3 m_start;      /* the position ReadOwner read */
    /* 0xF0 */ s32 m_comId;          /* the owner's com id (SetAdapter::GetComId) */
    /* 0xF4 */ int m_rangeFlags[16]; /* the range flags that OnCommand keeps */
    /* 0x134 */ u16 m_moveSound;     /* the sound id that UpdateSound requests */
    /* 0x138 */ AudioLoopHandle m_sound;
    /* 0x154 */ Vector3 m_lastPosition; /* the position at the last sound update */
    /* The time of the sync types: every update adds the time of the character info's m_frameTime to
     * it; it starts at g_gameState.clock.stageTime. */
    /* 0x160 */ float m_syncTime;
    /* 0x164 */ BitSet32 m_flags; /* Flag bits */
};
CHECK_SIZEOF_GC(FootingMovable, 0x168);
CHECK_SIZEOF_PS2(FootingMovable, 0x190);

} // namespace FootingMovable

#endif
