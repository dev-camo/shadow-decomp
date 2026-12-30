/* Player::Shadow::Super (class name from RTTI) and its implementation object Super::Impl.
 * Definitions are in reverse address order (deferred inlining emits a file's functions last-defined
 * first). Super::Impl and its member names are inferred from their bodies. */
#include "Game/PlayerShadowSuper.h"
#include "Game/CharacterFile.h"
#include "Game/EffectLauncher.h"
#include "Game/MinMax.h"
#include "Game/WeaponGunBase.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerOption.h"
#include "Game/PlayerWeaponBase.h"
#include "Game/SetClumpWorld.h"
#include "Game/ToRwMatrix.h"
#include "Game/GameState.h"
#include "Game/CharacterResourceManager.h"
#include "Game/ResourceManager.h"
#include "Game/MotionBinding.h"
#include "Game/MaterialParam.h"
#include "Game/ClumpUtility.h"
#include "Game/UpdateClumpUVAnim.h"
#include "Game/LandManager.h"
#include "Game/ClumpAttribute.h"
#include "Game/Geometry.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include "layout_check.h"

#ifdef SHADOW_MATCHING
/* Matching workaround: a declaration of Game/WeaponChaosSpear.cpp's factory that returns the base
 * class. Player::Shadow::Super::Impl's constructor (USA (GUPE8P) 0x8027EFC4) lets CreateChaosSpear
 * build its result in a boost::shared_ptr<Weapon::WeaponGunBase> and destroys it as one, with no
 * conversion, while the factory itself (0x802F0740) builds a
 * boost::shared_ptr<Weapon::ChaosSpear::ChaosSpear> and returns it without one. The two
 * specializations are different types with the same layout, so only matching builds use this
 * declaration; portable builds use the factory's own declaration in Game/WeaponChaosSpear.h and
 * convert its result. Revisit if the factory's original declaration is found. */
boost::shared_ptr<Weapon::WeaponGunBase> CreateChaosSpear(const boost::weak_ptr<CharInfo> &owner);
#else
#include "Game/WeaponChaosSpear.h"
#endif

namespace Player {
namespace Shadow {

/* The resource indices of the four animated models and of the five models that the player's
 * motion switches between (-1: none). */
static const int s_motionModelIds[4] = {
    SuperShadowFile::EFFSUPERSHADOW_DFF, SuperShadowFile::SUPERSHADOW_DFF,
    SuperShadowFile::SUPERSHADOWLTE_DFF, SuperShadowFile::SUPERSHADOWRTE_DFF};
static const int s_switchModelIds[5] = {
    -1, SuperShadowFile::SUPERSHADOW_MABUTA01_DFF, SuperShadowFile::SUPERSHADOW_MABUTA02_DFF,
    SuperShadowFile::SUPERSHADOW_MABUTA03_DFF, SuperShadowFile::SUPERSHADOW_MABUTA04_DFF};

/* Takes clump out of its world, if it is in one. */
inline void RemoveClumpFromWorld(RpClump *clump) {
    if (clump != 0) {
        RpWorld *world = RpClumpGetWorld(clump);
        if (world != 0) {
            RpWorldRemoveClump(world, clump);
        }
    }
}

/* The super form's extra models: four animated with the player's motion, two placed on a frame of
 * the player and five more of which one is shown at a time. */
class Super::Impl {
  public:
    /* Lifecycle states stored in m_state (inferred; kept as int because the PS2 release SLUS-21261
     * loads m_state as a 4-byte word at 0x550B88). */
    enum State { STATE_WAIT_RESOURCES = 0, STATE_ACTIVE = 1, STATE_FADE_OUT = 2 };

    Impl(const boost::shared_ptr<PlayerBase> &player);
    ~Impl();

    /* Returns false once the fade-out has finished. */
    bool Update(float dt);

    void AddToWorld(RpClump *clump);
    void RemoveAll();
    void AddAll();
    void UpdateVisibility();
    void UpdateModels(float dt);
    void Release();
    void Load();
    void FadeOut(float dt);
    void ResetFade();
    void WaitForResources();

    /* 0x00 */ Super **m_slot;
    /* 0x04 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x0C */ MotionBinding *m_motionBindings[4];
    /* 0x1C */ PlayerMotionNode *m_headNode;
    /* 0x20 */ RpClump *m_models[2];
    /* 0x28 */ int m_switchIndex;
    /* 0x2C */ RpClump *m_switchModels[5];
    /* 0x40 */ MaterialParam m_materialParam;
    /* 0x6C */ float m_fade;
    /* 0x70 */ bool m_hidden;
    /* 0x74 */ int m_state;
};
CHECK_SIZEOF(Super::Impl, 0x78);

/* m_slot is left for Super's constructor to set. */
Super::Impl::Impl(const boost::shared_ptr<PlayerBase> &player) : m_player(player), m_hidden(false) {
    CharacterResourceManagerSingleton::Instance()->AddRef(
        CharacterResourceManager::KIND_SUPER_SHADOW);
    LoadEffectLauncher(EFFECT_LAUNCHER_SUPER_SHADOW);
    for (int i = 0; i < 4; i++) {
        m_motionBindings[i] = 0;
    }
    m_headNode = 0;
    m_models[0] = 0;
    m_models[1] = 0;
    m_switchIndex = 0;
    for (int i = 0; i < 5; i++) {
        m_switchModels[i] = 0;
    }
    m_fade = 1.0f;
    m_materialParam.SetAlpha(m_fade);
    if (m_player->m_motion != 0) {
        m_player->m_motion->SetAlpha(0.0f);
    }
    m_player->m_status.Set(PlayerStatus::Super);
    if (g_gameState.currentStage.stageNumber == 710) {
        m_player->m_status.Set(PlayerStatus::SuperFlight);
    }
    m_player->SetUnlimitedBullet(true);
    {
        boost::weak_ptr<CharInfo> owner =
            m_player->m_options->GetOption(PlayerOptions::OPTION_EXTERNAL);
#ifdef SHADOW_MATCHING
        m_player->m_weapon->AddWeapon(
            boost::shared_ptr<Weapon::WeaponBase>(CreateChaosSpear(owner)), 999);
#else
        boost::shared_ptr<Weapon::WeaponGunBase> weapon(CreateChaosSpear(owner));
        m_player->m_weapon->AddWeapon(boost::shared_ptr<Weapon::WeaponBase>(weapon), 999);
#endif
        m_player->m_status.Set(PlayerStatus::WeaponLocked);
    }
    m_state = STATE_WAIT_RESOURCES;
}

Super::Impl::~Impl() {
    Release();
    CharacterResourceManagerSingleton::Instance()->Release(
        CharacterResourceManager::KIND_SUPER_SHADOW);
    ReleaseEffectLauncher(EFFECT_LAUNCHER_SUPER_SHADOW);
}

bool Super::Impl::Update(float dt) {
    switch (m_state) {
    case STATE_WAIT_RESOURCES:
        WaitForResources();
        break;
    case STATE_ACTIVE:
        ResetFade();
        break;
    case STATE_FADE_OUT:
        FadeOut(dt);
        if (m_fade <= 0.0f) {
            RemoveAll();
            return false;
        }
        break;
    }
    UpdateModels(dt);
    UpdateVisibility();
    return true;
}

void Super::Impl::WaitForResources() {
    if (CharacterResourceManagerSingleton::Instance()->IsLoaded(
            CharacterResourceManager::KIND_SUPER_SHADOW)) {
        Load();
        m_state = STATE_ACTIVE;
        if (m_player->m_motion != 0) {
            ResourceManager *manager = ResourceManager::Instance();
            int key = CharacterResourceManagerSingleton::Instance()->GetResourceKey(
                CharacterResourceManager::KIND_SUPER_SHADOW);
            m_player->m_motion->m_firstSuperMotionId =
                manager->GetMotionId(key, SuperShadowFile::SUPERSHADOW_MTP);
        }
    }
}

void Super::Impl::ResetFade() {
    m_fade = 1.0f;
    m_materialParam.SetAlpha(m_fade);
    if (m_player->m_motion != 0) {
        m_player->m_motion->SetAlpha(0.0f);
    }
}

void Super::Impl::FadeOut(float dt) {
    m_fade -= dt / 0.3f;
    m_fade = Max(m_fade, 0.0f);
    m_materialParam.SetAlpha(m_fade);
    if (m_player->m_motion != 0) {
        m_player->m_motion->SetAlpha(1.0f - m_fade);
    }
}

void Super::Impl::Load() {
    ResourceManager *manager = ResourceManager::Instance();
    int key = CharacterResourceManagerSingleton::Instance()->GetResourceKey(
        CharacterResourceManager::KIND_SUPER_SHADOW);
    if (m_player->m_motion != 0) {
        _stMtnPlayWork *controls[4];
        _stMtnPlayWork *control = m_player->m_motion->GetPlayWork();
        controls[0] = control;
        controls[1] = control;
        m_player->m_motion->GetHandPlayWorks(controls[2], controls[3]);
        for (int i = 0; i < 4; i++) {
            RpClump *clump = static_cast<RpClump *>(manager->GetData(key, s_motionModelIds[i]));
            if (clump != 0 && controls[i] != 0) {
                clump = RpClumpClone(clump);
                m_motionBindings[i] = new MotionBinding(clump, controls[i]);
                SetClumpMaterialParam(clump, &m_materialParam);
            }
        }
        m_headNode = m_player->m_motion->GetNode(PlayerMotion::NODE_HEAD);
        m_models[0] =
            static_cast<RpClump *>(manager->GetData(key, SuperShadowFile::SUPERSHADOW_EYE_L_DFF));
        m_models[1] =
            static_cast<RpClump *>(manager->GetData(key, SuperShadowFile::SUPERSHADOW_EYE_R_DFF));
        for (int i = 0; i < 2; i++) {
            if (m_models[i] != 0) {
                m_models[i] = RpClumpClone(m_models[i]);
                SetClumpMaterialParam(m_models[i], &m_materialParam);
            }
        }
        for (int i = 0; i < 5; i++) {
            if (s_switchModelIds[i] >= 0) {
                m_switchModels[i] =
                    static_cast<RpClump *>(manager->GetData(key, s_switchModelIds[i]));
                if (m_switchModels[i] != 0) {
                    m_switchModels[i] = RpClumpClone(m_switchModels[i]);
                    SetClumpMaterialParam(m_switchModels[i], &m_materialParam);
                    objRpClumpForAllAtomicsToHide(m_switchModels[i]);
                }
            }
        }
    }
    AddAll();
}

void Super::Impl::Release() {
    RemoveAll();
    for (int i = 0; i < 4; i++) {
        if (m_motionBindings[i] != 0) {
            RpClump *clump = m_motionBindings[i]->GetClump();
            delete m_motionBindings[i];
            m_motionBindings[i] = 0;
            RpClumpDestroy(clump);
        }
    }
    for (int i = 0; i < 2; i++) {
        if (m_models[i] != 0) {
            RpClumpDestroy(m_models[i]);
            m_models[i] = 0;
        }
    }
    for (int i = 0; i < 5; i++) {
        if (m_switchModels[i] != 0) {
            RpClumpDestroy(m_switchModels[i]);
            m_switchModels[i] = 0;
        }
    }
}

void Super::Impl::UpdateModels(float dt) {
    for (int i = 0; i < 4; i++) {
        if (m_motionBindings[i] != 0) {
            UpdateClumpUVAnim(m_motionBindings[i]->GetClump(), dt, -1.0f);
            m_motionBindings[i]->Update();
        }
    }
    if (m_headNode != 0) {
        RwMatrix modelling = ToRwMatrix(*m_headNode->matrix);
        for (int i = 0; i < 2; i++) {
            if (m_models[i] != 0) {
                RwFrame *frame = static_cast<RwFrame *>(m_models[i]->object.parent);
                frame->modelling = modelling;
                RwFrameUpdateObjects(frame);
            }
        }
        for (int i = 0; i < 5; i++) {
            if (m_switchModels[i] != 0) {
                RwFrame *frame = static_cast<RwFrame *>(m_switchModels[i]->object.parent);
                frame->modelling = modelling;
                RwFrameUpdateObjects(frame);
            }
        }
        if (!m_hidden) {
            int index = m_player->m_motion->GetEyelidFrame();
            if (m_switchIndex != index) {
                if (m_switchModels[m_switchIndex] != 0) {
                    objRpClumpForAllAtomicsToHide(m_switchModels[m_switchIndex]);
                }
                m_switchIndex = index;
                if (m_switchModels[m_switchIndex] != 0) {
                    objRpClumpForAllAtomicsToRender(m_switchModels[m_switchIndex]);
                }
            }
        }
    }
}

/* Hides the models while the player's IsHidden returns true and shows them again when it returns
 * false. */
void Super::Impl::UpdateVisibility() {
    if (m_player->IsHidden()) {
        if (!m_hidden) {
            m_hidden = true;
            for (int i = 0; i < 4; i++) {
                if (m_motionBindings[i] != 0 && m_motionBindings[i]->GetClump() != 0) {
                    objRpClumpForAllAtomicsToHide(m_motionBindings[i]->GetClump());
                }
            }
            for (int i = 0; i < 2; i++) {
                if (m_models[i] != 0) {
                    objRpClumpForAllAtomicsToHide(m_models[i]);
                }
            }
            if (m_switchModels[m_switchIndex] != 0) {
                objRpClumpForAllAtomicsToHide(m_switchModels[m_switchIndex]);
            }
        }
    } else if (m_hidden) {
        m_hidden = false;
        for (int i = 0; i < 4; i++) {
            if (m_motionBindings[i] != 0 && m_motionBindings[i]->GetClump() != 0) {
                objRpClumpForAllAtomicsToRender(m_motionBindings[i]->GetClump());
            }
        }
        for (int i = 0; i < 2; i++) {
            if (m_models[i] != 0) {
                objRpClumpForAllAtomicsToRender(m_models[i]);
            }
        }
        if (m_switchModels[m_switchIndex] != 0) {
            objRpClumpForAllAtomicsToRender(m_switchModels[m_switchIndex]);
        }
    }
}

void Super::Impl::AddAll() {
    for (int i = 0; i < 4; i++) {
        if (m_motionBindings[i] != 0) {
            AddToWorld(m_motionBindings[i]->GetClump());
        }
    }
    for (int i = 0; i < 2; i++) {
        if (m_models[i] != 0) {
            AddToWorld(m_models[i]);
        }
    }
    for (int i = 0; i < 5; i++) {
        if (m_switchModels[i] != 0) {
            AddToWorld(m_switchModels[i]);
        }
    }
}

void Super::Impl::RemoveAll() {
    for (int i = 0; i < 4; i++) {
        if (m_motionBindings[i] != 0) {
            RemoveClumpFromWorld(m_motionBindings[i]->GetClump());
        }
    }
    for (int i = 0; i < 2; i++) {
        if (m_models[i] != 0) {
            RemoveClumpFromWorld(m_models[i]);
        }
    }
    for (int i = 0; i < 5; i++) {
        if (m_switchModels[i] != 0) {
            RemoveClumpFromWorld(m_switchModels[i]);
        }
    }
}

void Super::Impl::AddToWorld(RpClump *clump) {
    if (clump != 0) {
        WorldIndex index = GetWorldIndex(GetClumpWorldParm(clump));
        LandManager *worlds = LandManager::Instance();
        RpWorld *world = worlds->GetWorld(index);
        if (world != 0) {
            SetClumpWorld(world, clump);
        }
    }
}

Super::Super(Task *parent, const boost::shared_ptr<PlayerBase> &player, Super **slot)
    : Task(parent), m_impl(new Impl(player)) {
    m_name = "Super";
    m_impl->m_slot = slot;
    if (m_impl->m_slot != 0) {
        *m_impl->m_slot = this;
    }
}

Super::~Super() {
    if (m_impl->m_slot != 0) {
        *m_impl->m_slot = 0;
    }
}

void Super::Update(float dt) {
    if (!m_impl->Update(dt)) {
        Finish();
    }
}

void Super::End() {
    if (m_impl->m_slot != 0) {
        *m_impl->m_slot = 0;
        m_impl->m_slot = 0;
    }
    m_impl->m_player->m_status.Reset(PlayerStatus::Super);
    m_impl->m_player->m_status.Reset(PlayerStatus::SuperFlight);
    m_impl->m_player->SetUnlimitedBullet(false);
    m_impl->m_player->m_status.Reset(PlayerStatus::WeaponLocked);
    if (m_impl->m_player->m_weapon != 0) {
        m_impl->m_player->m_weapon->CastWeapon();
    }
    m_impl->m_state = Impl::STATE_FADE_OUT;
}

} // namespace Shadow
} // namespace Player
