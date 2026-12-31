#ifndef GAME_GADGET_CYBER_ELECSECURITYCODEGENERATOR_H
#define GAME_GADGET_CYBER_ELECSECURITYCODEGENERATOR_H

#include "Game/Common/CharInfo.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "boost/shared_ptr.hpp"
#include <list>
#include "layout_check.h"

class ElecSecurityCode;

/* The gadget parameters in the order of the ELEC_SECURITY descriptor's table, whose entry names
 * give the member names. SetAdapter::GetParams reads them from the owner. */
struct ElecSecurityCodeGeneratorParams {
    /* 0x00 */ s32 type; /* ElecSecurityCode::Type of the first code */
    /* 0x04 */ float range;
};
CHECK_SIZEOF(ElecSecurityCodeGeneratorParams, 0x8);

/* ElecSecurityCodeGenerator (class name from RTTI; the gadget's descriptor is "ELEC_SECURITY"):
 * once the nearest character info comes within its range, it creates an ElecSecurityCode turned
 * towards that character info, and it updates its codes, deleting each one whose update returns
 * false, until none is left. Then it removes its owner from the owner set; when the set is empty
 * afterwards and the com id is not 0, it sets that id's state to 1. It then finishes. It shows
 * SECURITY.BIN only in the debug display (behaviour inferred). Method names marked "(name
 * inferred)" are not original. */
class ElecSecurityCodeGenerator : public Gadget {
  public:
    /* The values of m_state (names inferred). */
    enum State {
        STATE_WAITING = 0, /* for a character info in range */
        STATE_ACTIVE = 1   /* updates the codes */
    };

    ElecSecurityCodeGenerator(Task *parent, SetAdapter *owner);
    virtual ~ElecSecurityCodeGenerator();
    virtual void UpdateBody(float dt);
    /* Creates the model if there is none yet, places it and draws a debug sphere of the search
     * range (behaviour inferred). */
    virtual void UpdateDebug(float);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the generator under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests SECURITY.BIN and creates the owner set for the kind 0x7D4, the id in the descriptor
     * (name inferred). */
    static void Initialize();
    /* Deletes the owner set (name inferred). */
    static void Finalize();

    /* Copies the owner's position, rotation, parameters and com id into the generator (name
     * inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model at the character info's position (name inferred). */
    void UpdateModelMatrix();
    /* True when the nearest character info is within the range (name inferred). */
    bool IsCharInfoInRange();

    static const char *s_name;

    /* 0x30 */ std::list<ElecSecurityCode *> m_codes;
    /* The player nearest to the code that split last (ElecSecurityCode::Update). Once no code is
     * left, it gets the score: SCORE_ELEC_GUN_SECURITY or SCORE_ELEC_EGG_SECURITY (name
     * inferred). */
    /* 0x3C */ boost::shared_ptr<CharInfo> m_breaker;
    /* 0x44 */ ElecSecurityCodeGeneratorParams m_params;
    /* 0x4C */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x54 */ GadgetModelInfo *m_model; /* created by the debug display only */
    /* 0x58 */ u8 m_comId;               /* the owner's com id (SetAdapter::GetComId) */
    /* 0x5C */ s32 m_loadedType;         /* the type the model was set up with */
    /* 0x60 */ s32 m_state;              /* State */
    /* Unclassified storage in the original 0x68-byte allocation; no accesses are identified. */
    /* 0x64 */ u8 field_0x64[4];
};
CHECK_SIZEOF(ElecSecurityCodeGenerator, 0x68);
CHECK_SIZEOF(std::list<void *>, 0xC);
CHECK_SIZEOF(std::list<ElecSecurityCode *>, 0xC);

#endif
