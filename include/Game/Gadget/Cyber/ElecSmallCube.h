#ifndef GAME_GADGET_CYBER_ELECSMALLCUBE_H
#define GAME_GADGET_CYBER_ELECSMALLCUBE_H
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Collision/CharaColliAttack.h"

/* Class name from RTTI; member names and virtual entry-point names are inferred. */
class ElecSmallCube : public Gadget {
  public:
    ElecSmallCube(Task *parent, SetAdapter *owner);
    virtual ~ElecSmallCube();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);
    /* Descriptor hooks (names inferred): Initialize loads "SMALLROLLCUBE.BIN"; Finalize does
     * nothing. */
    static void Initialize();
    static void Finalize();
    /* Allocates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Copies the owner position and rotation (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Applies the character transform to the model (name inferred). */
    void UpdateModelMatrix();
    /* Advances the rotation interpolation (name inferred). */
    void UpdateRotation(float dt);
    /* Marks the cube for destruction when attacked (name inferred). */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Spawns the 3D crash debris effect from model entry 1 (name inferred). */
    void StartCrashEffect();
    /* The values of m_state (names inferred). */
    enum State { STATE_IDLE = 0, STATE_BREAKING = 1 };

    static const char *s_name;
    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ GadgetModelInfo *m_model;
    /* STATE_IDLE standing and rotating, STATE_BREAKING destroyed on the next update (inferred). */
    /* 0x3C */ State m_state;
    /* 0x40 */ float m_timer;
    /* 0x44 */ Angle3 m_rotationFrom;
    /* 0x50 */ Angle3 m_rotationTo;
    /* Unclassified storage in the original 0x60-byte allocation; no accesses are identified. */
    /* 0x5C */ unsigned char field_0x5C[4];

  private:
    void PickNextRotation();
};
CHECK_SIZEOF(ElecSmallCube, 0x60);
#endif
