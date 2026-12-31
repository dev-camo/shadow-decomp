#ifndef GAME_GADGET_CYBER_ELECROLLHEXA_H
#define GAME_GADGET_CYBER_ELECROLLHEXA_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Collision/CharaColliAttack.h"

/* Class name from RTTI; member names and method names are inferred. */
class ElecRollHexa : public Gadget {
  public:
    ElecRollHexa(Task *parent, SetAdapter *owner);
    virtual ~ElecRollHexa();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);
    /* Requests ROLLHEXA.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Allocates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Copies position, rotation and rotate speed from owner (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places m_model at m_charInfo's position raised by m_heightOffset and yaw rotation (name
     * inferred). */
    void UpdateModelMatrix();
    /* Advances m_timer and updates yaw rotation and vertical bobbing offset (name inferred). */
    void UpdateMotion();
    /* The damage callback, for attacks with a strength above 1: the result is
     * ATTACK_RESULT_DESTROYED and m_state becomes STATE_BREAKING (name inferred). */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Plays SE_Z2065_CWALL_BREAK and spawns break debris from model part 1 (name inferred). */
    void ShowBreakEffect();

    /* The values of m_state (names inferred). */
    enum State { STATE_IDLE = 0, STATE_BREAKING = 1 };

    static const char *s_name;

    /* 0x30 */ float m_rotateSpeed;
    /* 0x34 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x3C */ GadgetModelInfo *m_model;
    /* 0x40 */ float m_timer;
    /* 0x44 */ float m_heightOffset;
    /* 0x48 */ State m_state; /* STATE_IDLE rotating/bobbing, STATE_BREAKING breaking (inferred) */
    /* Unclassified storage in the original 0x50-byte allocation; no accesses are identified. */
    /* 0x4C */ unsigned char field_0x4C[4];
};
CHECK_SIZEOF(ElecRollHexa, 0x50);

#endif
