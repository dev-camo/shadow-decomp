#ifndef GAME_GADGET_CYBER_ELECCIRCUITCOLLI_H
#define GAME_GADGET_CYBER_ELECCIRCUITCOLLI_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* ElecCircuitColli (class name from RTTI; the gadget's descriptor is "ELEC_CIRCUITCOLLI"). Member
 * and method names are inferred. */
class ElecCircuitColli : public Gadget {
  public:
    ElecCircuitColli(Task *parent, SetAdapter *owner);
    virtual ~ElecCircuitColli();
    virtual void UpdateBody(float dt);
    virtual void UpdateDebug(float);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Descriptor hooks (names inferred): both do nothing. */
    static void Initialize();
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position and rotation into the gadget (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Calls m_charCollision's DrawDebug when m_charCollision is not null (name inferred). */
    void DrawDebug();
    /* The collision callback of m_charCollision: passes each character in the hits to OnHitChar
     * (name inferred). */
    void OnCollision(ColliDetectArgs &args);
    /* The callback of m_charCollision for the end of a collision: passes 0x40000 and -1 to the
     * collision object's SetRangeFlags (name inferred). */
    void OnCollisionEnd(ColliDetectArgs &args);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
};
CHECK_SIZEOF(ElecCircuitColli, 0x40);

#endif
