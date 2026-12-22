/* Player::Shadow::Super (class name from RTTI) and the object it owns. Definitions are in reverse
 * address order (deferred inlining emits a file's functions last-defined first). Member names of
 * UnkSuperObject_8027EFC4 are inferred from their bodies. */
#include "Game/PlayerShadowSuper.h"
#include "Game/MinMax.h"
#include "Game/WeaponGunBase.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerOption.h"
#include "Game/PlayerWeaponBase.h"
#include "Game/PJSLauncher.h"
#include "Game/SetClumpWorld.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80078C88.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_80015A7C.h"
#include "Game/fn_80027D5C.h"
#include "Game/fn_80038198.h"
#include "Game/fn_80038E84.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80169350.h"
#include "Game/fn_8040_vector_types.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include "layout_check.h"

#ifdef SHADOW_MATCHING
/* Matching workaround: a declaration of Game/ChaosSpear.cpp's factory that returns the base
 * class. The object's constructor (USA (GUPE8P) 0x8027EFC4) lets fn_802F0740 build its result in
 * a boost::shared_ptr<Weapon::WeaponGunBase> and destroys it as one, with no conversion, while the
 * factory itself (0x802F0740) builds a boost::shared_ptr<Weapon::ChaosSpear::ChaosSpear> and
 * returns it without one. The two specializations are different types with the same layout, so
 * only matching builds use this declaration; portable builds use the factory's own declaration
 * in Game/ChaosSpear.h and convert its result. Revisit if the factory's original declaration is
 * found. */
extern "C" boost::shared_ptr<Weapon::WeaponGunBase>
fn_802F0740(const boost::weak_ptr<CharInfo> &owner);
#else
#include "Game/ChaosSpear.h"
#endif

namespace Player {
namespace Shadow {

/* The resource indices of the four animated models and of the five models that the player's
 * motion switches between (-1: none). */
static const int s_motionModelIds[4] = {3, 4, 5, 6};
static const int s_switchModelIds[5] = {-1, 9, 10, 11, 12};

/* An inline with fn_800591F0's body (name inferred): UpdateModels (USA (GUPE8P) 0x8027E70C) has
 * this conversion in its own code, followed by a copy of the result, which a call to fn_800591F0
 * does not give. */
inline RwMatrix ToRwMatrix(const Fn8040Matrix34 &matrix) {
    RwMatrix result;
    result.right.x = matrix.values[0][0];
    result.right.y = matrix.values[1][0];
    result.right.z = matrix.values[2][0];
    result.up.x = matrix.values[0][1];
    result.up.y = matrix.values[1][1];
    result.up.z = matrix.values[2][1];
    result.at.x = matrix.values[0][2];
    result.at.y = matrix.values[1][2];
    result.at.z = matrix.values[2][2];
    result.pos.x = matrix.values[0][3];
    result.pos.y = matrix.values[1][3];
    result.pos.z = matrix.values[2][3];
    result.flags = result.pad1 = result.pad2 = result.pad3 = 0;
    return result;
}

/* Takes clump out of its world, if it is in one. */
inline void RemoveClumpFromWorld(RpClump *clump) {
    if (clump != 0) {
        RpWorld *world = fn_8046256C(clump);
        if (world != 0) {
            fn_804623EC(world, clump);
        }
    }
}

/* The super form's extra models: four animated with the player's motion, two placed on a frame of
 * the player and five more of which one is shown at a time. */
class UnkSuperObject_8027EFC4 {
  public:
    UnkSuperObject_8027EFC4(const boost::shared_ptr<PlayerBase> &player);
    ~UnkSuperObject_8027EFC4();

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
    /* 0x0C */ Unk80015A7C *m_motionModels[4];
    /* 0x1C */ UnkMotionRecord_800AAB74 *m_record;
    /* 0x20 */ RpClump *m_models[2];
    /* 0x28 */ int m_switchIndex;
    /* 0x2C */ RpClump *m_switchModels[5];
    /* 0x40 */ Unk801A35ACParameters m_parameters;
    /* 0x6C */ float m_fade;
    /* 0x70 */ bool m_hidden;
    /* 0x74 */ int m_state;
};
CHECK_SIZEOF(UnkSuperObject_8027EFC4, 0x78);

/* m_slot is left for Super's constructor to set. */
UnkSuperObject_8027EFC4::UnkSuperObject_8027EFC4(const boost::shared_ptr<PlayerBase> &player)
    : m_player(player), m_hidden(false) {
    UnkManager_80078C88Singleton::Instance()->AddRef(0xE);
    fn_801D2DE8(2);
    for (int i = 0; i < 4; i++) {
        m_motionModels[i] = 0;
    }
    m_record = 0;
    m_models[0] = 0;
    m_models[1] = 0;
    m_switchIndex = 0;
    for (int i = 0; i < 5; i++) {
        m_switchModels[i] = 0;
    }
    m_fade = 1.0f;
    m_parameters.SetAlpha(m_fade);
    if (m_player->field_0x230 != 0) {
        m_player->field_0x230->fn_800AA58C(0.0f);
    }
    m_player->field_0xA8.Set(0x24);
    if (lbl_8057D6A0.field_0xA8.field_0x0 == 710) {
        m_player->field_0xA8.Set(0x25);
    }
    fn_80079334(m_player.get(), true);
    {
        boost::weak_ptr<CharInfo> owner = m_player->field_0x254->fn_800AADA4(1);
#ifdef SHADOW_MATCHING
        m_player->field_0x238->fn_800ADDD8(
            boost::shared_ptr<Weapon::WeaponBase>(fn_802F0740(owner)), 999);
#else
        boost::shared_ptr<Weapon::WeaponGunBase> weapon(fn_802F0740(owner));
        m_player->field_0x238->fn_800ADDD8(boost::shared_ptr<Weapon::WeaponBase>(weapon), 999);
#endif
        m_player->field_0xA8.Set(0x33);
    }
    m_state = 0;
}

/* Matching workaround: MWCC with -inline noauto,level=1,deferred inlines boost::checked_delete
 * into boost::scoped_ptr<UnkSuperObject_8027EFC4>::~scoped_ptr unless auto_inline is enabled on
 * this destructor (as in PlayerShadowMotionEye.cpp). Revisit if the project's global MWCC flags
 * change. */
#pragma auto_inline on
UnkSuperObject_8027EFC4::~UnkSuperObject_8027EFC4() {
    Release();
    UnkManager_80078C88Singleton::Instance()->Release(0xE);
    fn_801D2D14(2);
}
#pragma auto_inline reset

bool UnkSuperObject_8027EFC4::Update(float dt) {
    switch (m_state) {
    case 0:
        WaitForResources();
        break;
    case 1:
        ResetFade();
        break;
    case 2:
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

void UnkSuperObject_8027EFC4::WaitForResources() {
    if (UnkManager_80078C88Singleton::Instance()->IsLoaded(0xE)) {
        Load();
        m_state = 1;
        if (m_player->field_0x230 != 0) {
            UnkResourceManager_800122D4 *manager = UnkResourceManager_800122D4::Instance();
            int key = UnkManager_80078C88Singleton::Instance()->GetResourceKey(0xE);
            m_player->field_0x230->field_0x3E4 = manager->GetMotionId(key, 0xE);
        }
    }
}

void UnkSuperObject_8027EFC4::ResetFade() {
    m_fade = 1.0f;
    m_parameters.SetAlpha(m_fade);
    if (m_player->field_0x230 != 0) {
        m_player->field_0x230->fn_800AA58C(0.0f);
    }
}

void UnkSuperObject_8027EFC4::FadeOut(float dt) {
    m_fade -= dt / 0.3f;
    m_fade = Max(m_fade, 0.0f);
    m_parameters.SetAlpha(m_fade);
    if (m_player->field_0x230 != 0) {
        m_player->field_0x230->fn_800AA58C(1.0f - m_fade);
    }
}

void UnkSuperObject_8027EFC4::Load() {
    UnkResourceManager_800122D4 *manager = UnkResourceManager_800122D4::Instance();
    int key = UnkManager_80078C88Singleton::Instance()->GetResourceKey(0xE);
    if (m_player->field_0x230 != 0) {
        _stMtnPlayWork *controls[4];
        _stMtnPlayWork *control = m_player->field_0x230->fn_800AA758();
        controls[0] = control;
        controls[1] = control;
        m_player->field_0x230->fn_800AA748(controls[2], controls[3]);
        for (int i = 0; i < 4; i++) {
            RpClump *clump = static_cast<RpClump *>(manager->GetData(key, s_motionModelIds[i]));
            if (clump != 0 && controls[i] != 0) {
                clump = fn_80457090(clump);
                m_motionModels[i] = new Unk80015A7C(clump, controls[i]);
                fn_80038198(clump, &m_parameters);
            }
        }
        m_record = m_player->field_0x230->fn_800AA760(2);
        m_models[0] = static_cast<RpClump *>(manager->GetData(key, 7));
        m_models[1] = static_cast<RpClump *>(manager->GetData(key, 8));
        for (int i = 0; i < 2; i++) {
            if (m_models[i] != 0) {
                m_models[i] = fn_80457090(m_models[i]);
                fn_80038198(m_models[i], &m_parameters);
            }
        }
        for (int i = 0; i < 5; i++) {
            if (s_switchModelIds[i] >= 0) {
                m_switchModels[i] =
                    static_cast<RpClump *>(manager->GetData(key, s_switchModelIds[i]));
                if (m_switchModels[i] != 0) {
                    m_switchModels[i] = fn_80457090(m_switchModels[i]);
                    fn_80038198(m_switchModels[i], &m_parameters);
                    fn_80038FC0(m_switchModels[i]);
                }
            }
        }
    }
    AddAll();
}

void UnkSuperObject_8027EFC4::Release() {
    RemoveAll();
    for (int i = 0; i < 4; i++) {
        if (m_motionModels[i] != 0) {
            RpClump *clump = m_motionModels[i]->fn_8027E4D8();
            delete m_motionModels[i];
            m_motionModels[i] = 0;
            fn_80457468(clump);
        }
    }
    for (int i = 0; i < 2; i++) {
        if (m_models[i] != 0) {
            fn_80457468(m_models[i]);
            m_models[i] = 0;
        }
    }
    for (int i = 0; i < 5; i++) {
        if (m_switchModels[i] != 0) {
            fn_80457468(m_switchModels[i]);
            m_switchModels[i] = 0;
        }
    }
}

void UnkSuperObject_8027EFC4::UpdateModels(float dt) {
    for (int i = 0; i < 4; i++) {
        if (m_motionModels[i] != 0) {
            fn_80039B94(m_motionModels[i]->field_0x0, dt, -1.0f);
            m_motionModels[i]->fn_800159AC();
        }
    }
    if (m_record != 0) {
        RwMatrix modelling = ToRwMatrix(*m_record->field_0x0);
        for (int i = 0; i < 2; i++) {
            if (m_models[i] != 0) {
                RwFrame *frame = static_cast<RwFrame *>(m_models[i]->object.parent);
                frame->modelling = modelling;
                fn_8048722C(frame);
            }
        }
        for (int i = 0; i < 5; i++) {
            if (m_switchModels[i] != 0) {
                RwFrame *frame = static_cast<RwFrame *>(m_switchModels[i]->object.parent);
                frame->modelling = modelling;
                fn_8048722C(frame);
            }
        }
        if (!m_hidden) {
            int index = m_player->field_0x230->fn_800AA740();
            if (m_switchIndex != index) {
                if (m_switchModels[m_switchIndex] != 0) {
                    fn_80038FC0(m_switchModels[m_switchIndex]);
                }
                m_switchIndex = index;
                if (m_switchModels[m_switchIndex] != 0) {
                    fn_80038F94(m_switchModels[m_switchIndex]);
                }
            }
        }
    }
}

/* Hides the models while the player's fn_80073A20 returns true and shows them again when it
 * returns false. */
void UnkSuperObject_8027EFC4::UpdateVisibility() {
    if (m_player->fn_80073A20()) {
        if (!m_hidden) {
            m_hidden = true;
            for (int i = 0; i < 4; i++) {
                if (m_motionModels[i] != 0 && m_motionModels[i]->field_0x0 != 0) {
                    fn_80038FC0(m_motionModels[i]->field_0x0);
                }
            }
            for (int i = 0; i < 2; i++) {
                if (m_models[i] != 0) {
                    fn_80038FC0(m_models[i]);
                }
            }
            if (m_switchModels[m_switchIndex] != 0) {
                fn_80038FC0(m_switchModels[m_switchIndex]);
            }
        }
    } else if (m_hidden) {
        m_hidden = false;
        for (int i = 0; i < 4; i++) {
            if (m_motionModels[i] != 0 && m_motionModels[i]->field_0x0 != 0) {
                fn_80038F94(m_motionModels[i]->field_0x0);
            }
        }
        for (int i = 0; i < 2; i++) {
            if (m_models[i] != 0) {
                fn_80038F94(m_models[i]);
            }
        }
        if (m_switchModels[m_switchIndex] != 0) {
            fn_80038F94(m_switchModels[m_switchIndex]);
        }
    }
}

void UnkSuperObject_8027EFC4::AddAll() {
    for (int i = 0; i < 4; i++) {
        if (m_motionModels[i] != 0) {
            AddToWorld(m_motionModels[i]->field_0x0);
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

void UnkSuperObject_8027EFC4::RemoveAll() {
    for (int i = 0; i < 4; i++) {
        if (m_motionModels[i] != 0) {
            RemoveClumpFromWorld(m_motionModels[i]->fn_8027E4D8());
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

void UnkSuperObject_8027EFC4::AddToWorld(RpClump *clump) {
    if (clump != 0) {
        int index = fn_80169350(fn_80169364(clump));
        UnkManager_8003A840 *worlds = UnkManager_8003A840::Instance();
        RpWorld *world = worlds->GetWorld(index);
        if (world != 0) {
            SetClumpWorld(world, clump);
        }
    }
}

Super::Super(Task *parent, const boost::shared_ptr<PlayerBase> &player, Super **slot)
    : Task(parent), field_0x28(new UnkSuperObject_8027EFC4(player)) {
    m_name = "Super";
    field_0x28->m_slot = slot;
    if (field_0x28->m_slot != 0) {
        *field_0x28->m_slot = this;
    }
}

Super::~Super() {
    if (field_0x28->m_slot != 0) {
        *field_0x28->m_slot = 0;
    }
}

void Super::Update(float dt) {
    if (!field_0x28->Update(dt)) {
        Finish();
    }
}

void Super::fn_8027E0D8() {
    if (field_0x28->m_slot != 0) {
        *field_0x28->m_slot = 0;
        field_0x28->m_slot = 0;
    }
    field_0x28->m_player->field_0xA8.Reset(0x24);
    field_0x28->m_player->field_0xA8.Reset(0x25);
    fn_80079334(field_0x28->m_player.get(), false);
    field_0x28->m_player->field_0xA8.Reset(0x33);
    if (field_0x28->m_player->field_0x238 != 0) {
        field_0x28->m_player->field_0x238->UnkSlot11();
    }
    field_0x28->m_state = 2;
}

} // namespace Shadow
} // namespace Player
