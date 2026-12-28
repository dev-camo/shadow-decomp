#ifndef GAME_SETSEONESHOT_H
#define GAME_SETSEONESHOT_H

#include "Game/CharaColliBase.h"
#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* The gadget parameters in the order of the descriptor's table (names from the table's strings and
 * value labels). SetAdapter::GetParams copies them from the owner's record only when its parameter
 * size is 0x18; for another size it sets FLAG_ERROR of the record and copies nothing. Nothing
 * else initialises them, so such an owner leaves them indeterminate after construction and
 * unchanged by ResetFromOwner. */
struct SetSeOneShotParams {
    /* "SEID": the sound that the gadget plays. The table allows values up to 0xFFFFF, but
     * AudioManager::Play receives only the low 16 bits. */
    /* 0x00 */ u32 seId;
    /* "TYPE": SetSeOneShot::Type values (TYPE_ONLY_ONCE = "Type:OnlyOnce", TYPE_CALL_AGAIN =
     * "Type:CallAgain"). */
    /* 0x04 */ s32 type;
    /* "RangeType": SetSeOneShot::RangeType values (RANGE_SPHERE = "Range:Sphare", RANGE_BOX =
     * "Range:Box", RANGE_CAPSULE = "Range:Capsule", RANGE_CYLINDER = "Range:Cylinder"), the order
     * of the CharaColliBase range factory's values. */
    /* 0x08 */ s32 rangeType;
    /* "ColliParam0" to "ColliParam2": the radius of a sphere, capsule or cylinder, the half lengths
     * of a box along x, y and z, and the half length of a capsule or cylinder (in "ColliParam2");
     * the value labels give these names by range type. */
    /* 0x0C */ float colliParam0;
    /* 0x10 */ float colliParam1;
    /* 0x14 */ float colliParam2;
};
CHECK_SIZEOF(SetSeOneShotParams, 0x18);

/* SetSeOneShot (class name from RTTI; the gadget's descriptor is "SET_SE_ONESHOT"): a sound request
 * made when players are in a probe range (a sphere, box, capsule or cylinder by "RangeType"). While
 * the owner's com id is not 0 and its switch is on (SwitchManager), an update only clears m_played.
 * Otherwise the first player in the probe's hits (CharInfo::IsPlayer) whose weak reference still
 * locks ends the update:
 * - "Type:OnlyOnce": passes "SEID" to AudioManager::Play at the gadget's position, calls
 *   SetAdapter::Deactivate on its owner and finishes the task.
 * - "Type:CallAgain": passes "SEID" to AudioManager::Play the same way only when m_played is clear,
 *   then sets m_played. An update that finds no such character (or with another "TYPE") clears
 *   m_played. m_played is one latch for the whole gadget, not one per character: the first
 *   qualifying update after it clears makes a request, whichever character it finds. A character
 *   that enters while another is still qualifying gets no request, and a character that stays in
 *   the range gets another one after an update that clears the latch (one suppressed by the com id,
 *   or ResetFromOwner through ReadOwner). Both modes ignore AudioManager::Play's result: when no
 *   sound starts (for example for an id whose low 16 bits are 0xFFFF), "Type:CallAgain" still sets
 *   m_played and "Type:OnlyOnce" still reports its owner and finishes. The request has no owner key
 *   (AudioManager::Play receives 0). Behaviour inferred; method names marked "(name inferred)" are
 *   not original. */
class SetSeOneShot : public Gadget {
  public:
    /* Parameter "TYPE" values (names from s_typeLabels: "Type:OnlyOnce", "Type:CallAgain"). */
    enum Type { TYPE_ONLY_ONCE = 0, TYPE_CALL_AGAIN = 1, TYPE_COUNT = 2 };

    /* Parameter "RangeType" values (names from s_rangeTypeLabels: "Range:Sphare", "Range:Box",
     * "Range:Capsule", "Range:Cylinder"). */
    enum RangeType {
        RANGE_SPHERE = 0,
        RANGE_BOX = 1,
        RANGE_CAPSULE = 2,
        RANGE_CYLINDER = 3,
        RANGE_COUNT = 4
    };

    SetSeOneShot(Task *parent, SetAdapter *owner);
    virtual ~SetSeOneShot();
    virtual void UpdateBody(float dt);
    /* Reads the owner again (ReadOwner); creates the probe again when "RangeType" changed,
     * otherwise passes "ColliParam0", -2, "ColliParam1" and "ColliParam2" to the probe's SetSize;
     * then calls the probe's DrawDebug. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position and rotation into the character info, its com id into m_comId
     * (SetAdapter::GetComId) and its parameter block into m_params (only when the sizes match, see
     * SetSeOneShotParams), and clears m_played (name inferred). Requires a character info and an
     * owner with a record; on the copy path the record's 0x18 parameter bytes must be readable. */
    void ReadOwner(SetAdapter *owner);
    /* Releases the probe and creates the one of "RangeType" (flags 0x50100), or none for another
     * value (name inferred). Requires a character info. UpdateBody and ResetFromOwner use the
     * probe without checking for one. */
    void CreateCollision();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probe;
    /* 0x40 */ SetSeOneShotParams m_params;
    /* 0x58 */ s32 m_comId; /* the owner's com id (SetAdapter::GetComId) */
    /* Set by "Type:CallAgain" after its request, whether or not a sound started; the gadget-wide
     * latch described above (name inferred). */
    /* 0x5C */ bool m_played;
};
CHECK_SIZEOF(SetSeOneShot, 0x60);

#endif
