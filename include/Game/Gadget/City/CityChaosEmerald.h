#ifndef GAME_GADGET_CITY_CITYCHAOSEMERALD_H
#define GAME_GADGET_CITY_CITYCHAOSEMERALD_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* CityChaosEmerald (class name from RTTI): a gadget that shows the model CITYCHAOSEMERALD.BIN and
 * plays a sound at its position. When a player touches the model, it starts
 * STAGE_EFFECT_CHAOS_EMERALD at its position, plays SE_SY23_GETKEY, sets
 * g_gameState.currentStage.goalTouched to 1 and the state of its com id to 1, calls
 * SetAdapter::DeactivateAndKeepState on its owner and marks itself finished (behaviour inferred).
 * Method and member names are inferred. */
class CityChaosEmerald : public Gadget {
  public:
    CityChaosEmerald(Task *parent, SetAdapter *owner);
    virtual ~CityChaosEmerald();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests CITYCHAOSEMERALD.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position, rotation and com id into the gadget (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model at the character info's position, turned by its y rotation (name
     * inferred). */
    void UpdateModelMatrix();
    /* The model's collision callback (name inferred). */
    void OnCollision(ColliDetectArgs &args);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model; /* CITYCHAOSEMERALD.BIN */
    /* 0x40 */ s32 m_comId; /* the owner's com id (SetAdapter::GetComId) */
    /* 0x44 */ AudioLoopHandle m_sound;
};
CHECK_SIZEOF_GC(CityChaosEmerald, 0x60);
CHECK_SIZEOF_PS2(CityChaosEmerald, 0x80);

#endif
