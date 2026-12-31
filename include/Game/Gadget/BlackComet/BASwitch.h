#ifndef GAME_GADGET_BLACKCOMET_BASWITCH_H
#define GAME_GADGET_BLACKCOMET_BASWITCH_H

#include "Game/Common/CharCommand.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/Target.h"
#include "Game/System/BitSet.h"
#include "Game/GameInfo/GiMissionTarget.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace BASwitch {

/* The id of a free switch record (name inferred). */
enum { SWITCH_RECORD_FREE = -1 };

/* A record of the table of four that the BASwitch gadget keeps of the switches it has set (class
 * name inferred; the constructor is at USA (GUPE8P) 0x80301F10). The second id and flag are a
 * saved copy of the first ones, which SaveSwitchRecords takes and RestoreSwitchRecords puts back
 * (behaviour inferred). */
struct SwitchRecord {
    /* Makes the record free and clears both flags. */
    SwitchRecord();

    /* Matching workaround: the four members below are inferred inline members (names inferred). The
     * table's functions, which work on one record at a time, stay calls in their own file, as the
     * compiler leaves functions of their size only if they contain a call that could be expanded as
     * well: ClearSwitchRecords, which uses Clear (USA (GUPE8P) 0x80301CB8, 0x80301EA0 and
     * 0x80301EC0), SaveSwitchRecords with Save (0x80301F38) and RestoreSwitchRecords with Restore
     * (0x80301C94). Revisit when a release with copies turns up. */
    void Clear() {
        id = savedId = SWITCH_RECORD_FREE;
        on = savedOn = false;
    }

    void Save() {
        savedId = id;
        savedOn = on;
    }

    void Restore() {
        id = savedId;
        on = savedOn;
    }

    /* Whether the record belongs to the com id otherId (or is free, for SWITCH_RECORD_FREE). The
     * table's three searches stay calls (USA (GUPE8P) 0x80301F58, 0x80302970, 0x80302A28 and
     * 0x80303368), but the compiler expands them there if they compare the ids themselves. A direct
     * comparison also puts the parameter on the left, where the original has the record's id (cmpw
     * r0, r3 at 0x80301E34). A getter of the id would explain both as well. */
    bool HasId(s32 otherId) const {
        return id == otherId;
    }

    /* 0x0 */ s32 id; /* the com id, or SWITCH_RECORD_FREE */
    /* 0x4 */ s32 savedId;
    /* 0x8 */ bool on;
    /* 0x9 */ bool savedOn;
};
CHECK_SIZEOF(SwitchRecord, 0xC);

/* BASwitch::BASwitch (class name from RTTI; the gadget's descriptor is "BA Switch"): a switch that
 * shows three models of BASWITCH.BIN: the base (entry 0), the entry "blue" and the entry "red". An
 * accepted attack (see OnDamage) or a VacuumCommand while FLAG_RECOVERING is clear (see OnCommand)
 * turns the switch of its com id over (SwitchManager), plays a motion of the base and shows the
 * blue part while the switch is off and the red part while it is on. It also marks the switch in
 * the table of switch records when the id has a record or a free record is left, and, when the
 * stage has a dark mission, takes one from its count (switched off) or adds one to it (switched on)
 * (behaviour inferred). Method and member names marked "(name inferred)" are not original. */
class BASwitch : public Gadget {
  public:
    /* m_state values (names inferred): STATE_START after construction or a reset, STATE_RUN while
     * active, STATE_END never set here (present in the original dispatch). */
    enum State { STATE_START, STATE_RUN, STATE_END };

    /* The numbers of the motions of DM0604BASWITCHCORECASEBAR.MTP (names inferred from the states
     * of the switch that play them; in the file they end in "_b" and "_r"). */
    enum Motion { MOTION_OFF = 1, MOTION_ON = 2 };

    /* m_flags bits (names inferred). */
    enum Flag {
        FLAG_RECOVERING,      /* the recovery time is running */
        FLAG_PENDING_ON_SOUND /* SE_Z9058_BASWITCH2 is pending until the base motion ends */
    };

    /* Visual state selected by ShowState (enum and enumerator names inferred; single-byte
     * enumeration in the PS2 release (SLUS-21261) at 0x5F5954 (andi 0xff)): DISPLAY_OFF shows the
     * blue part (m_models[1]) and hides red, DISPLAY_ON shows the red part (m_models[2]) and hides
     * blue. */
    enum DisplayState { DISPLAY_OFF = 1, DISPLAY_ON = 2 };

    BASwitch(Task *parent, SetAdapter *owner);
    virtual ~BASwitch();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Gadget type hooks (names inferred). */
    static void Initialize();
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, rotation and com id into the gadget, returns to STATE_START and
     * clears the recovery time and the flags (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places each of the three models that exists at the character info's position, turned
     * about the y axis by the character info's rotation, and the mission target and the Target
     * above that position when each exists (name inferred). */
    void UpdateModelMatrix();
    /* The damage callback of the model (name inferred). In STATE_RUN, once the recovery time is
     * over, a body blow, a Chaos Blast, a bullet, a stick, a laser or an explosion turns the switch
     * over, starts the recovery time and gets ATTACK_RESULT_DAMAGED. Every other attack is
     * blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Turns the switch of the com id over (name inferred). A switch whose state in the manager is 1
     * is set to 0: the base model gets MOTION_OFF (GadgetModelInfo::RequestMotion),
     * ShowState(DISPLAY_OFF) runs, the dark mission's count goes down by one and the switch is
     * marked off in the table of switch records. Any other state is set to 1: MOTION_ON,
     * ShowState(DISPLAY_ON), the count goes up by one, FLAG_PENDING_ON_SOUND is set and the switch
     * is marked on. The count changes only when the stage has a dark mission, and the table is
     * written only when the id has a record or a free record is left (SetSwitchRecordOff,
     * SetSwitchRecordOn). Both play SE_Z9057_BASWITCH1. */
    void Toggle();
    /* Loads the three models, gives the base model's attack object the callback OnDamage when its
     * weak pointer can be locked, creates a particle control for each model that exists and calls
     * PlayRefExternal(-1) on each control that exists (name inferred). */
    void SetupModels();
    /* With DISPLAY_OFF (1, switched off) shows the blue part and hides the red one, with
     * DISPLAY_ON (2, switched on) the other way round, and passes the change to the particle
     * controls of those parts (Show for the shown part, Hide for the hidden one); each call is
     * made only when its model or particle control exists, and other values do nothing (name
     * inferred). */
    void ShowState(DisplayState state);
    /* The character info's command handler: a VacuumCommand turns the switch over (Toggle) and
     * starts the recovery time and sets FLAG_RECOVERING, unless FLAG_RECOVERING is already set;
     * unlike OnDamage it tests neither the recovery time nor the state. Every command is marked as
     * received (name inferred). */
    void OnCommand(CharCommand &command);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_models[3]; /* the base, "blue" and "red" */
    /* 0x50 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl>
        m_particleCtrls[3];                                        /* one for each model */
    /* 0x68 */ boost::shared_ptr<GiMissionTarget> m_missionTarget; /* name inferred */
    /* 0x70 */ State m_state;        /* STATE_START until first update after construction/reset */
    /* 0x74 */ float m_recoveryTime; /* seconds left in which attacks are rejected */
    /* 0x78 */ s32 m_comId;
    /* 0x7C */ boost::shared_ptr<Target> m_target; /* name inferred */
    /* Flag bits. FLAG_RECOVERING: the recovery time is running; FLAG_PENDING_ON_SOUND:
     * SE_Z9058_BASWITCH2 is pending, set when the switch is turned on and cleared when the base
     * model's IsMotionEnd(0) reports true and the sound is played (inferred). */
    /* 0x84 */ BitSet32 m_flags;
};
CHECK_SIZEOF(BASwitch, 0x88);

/* The table of switch records (USA (GUPE8P) 0x80584CE0, built by the static initialiser at
 * 0x80303704). Function names are inferred from their bodies and callers. */
/* Stage 604 ("DoomsBase2") callbacks in StageInfoTable::s_records (initialize, resume, startOver,
 * finish at USA (GUPE8P) 0x804C5244); each updates the switch table and returns true. */
bool OnStageInitialize();
bool OnStageResume();
bool OnStageStartOver();
bool OnStageFinish();
/* Copies each record's id and flag into its saved copy. */
void SaveSwitchRecords();
/* Marks the switch of id off in its record, or in the first free record when id has none; does
 * nothing when every record is taken by other ids. */
void SetSwitchRecordOff(s32 id);
/* As SetSwitchRecordOff, but marks the switch on. */
void SetSwitchRecordOn(s32 id);
/* Returns the flag of the record of id, or false when id has no record. */
bool IsSwitchRecordOn(s32 id);
/* Puts each record's saved id and flag back. */
void RestoreSwitchRecords();
/* Each calls ClearSwitchRecords. */
void ResetSwitchRecordsOnStartOver();
void ResetSwitchRecordsOnFinish();
/* Frees every record and clears both of its flags, as the record constructor does. */
void ClearSwitchRecords();
/* Calls SaveSwitchRecords; SavePoint calls it when a save point is activated. */
void SaveSwitches();
/* Calls IsSwitchRecordOn; the BAShield gadget reads its switch through it. */
bool IsSwitchOn(s32 id);

} // namespace BASwitch

#endif
