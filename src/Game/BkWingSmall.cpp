/* BkWingSmall, the BK_WINGSMALL enemy (class names from RTTI); original filename unknown. */
#include "Game/BkWingSmall.h"
#include "Game/EnemyRender.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/Random.h"
#include "Game/ResourceOneFile.h"
#include "Game/ResourceManager.h"
#include "Game/SoundId.h"
#include "Game/EnemyModel.h"
#include "Game/TaskManager.h"

/* Parameter groups passed to EnemyParamCommon's slot 0x40 (layout from its readers). */
const UnkEnemyParaEntry_800C9178 lbl_804C9480[2] = {
    {1, -1, -1, 30, 0},
    {1, -1, -1, 0, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F5368[1] = {
    {3, -1, -1, 30, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F5370[1] = {
    {4, -1, -1, 0, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F5378[1] = {
    {2, -1, -1, 0, 0},
};
const UnkEnemyParaGroup_800C961C lbl_804C9490[4] = {
    {lbl_804C9480, 2, -3},
    {lbl_805F5368, 1, -3},
    {lbl_805F5370, 1, -3},
    {lbl_805F5378, 1, -3},
};
const UnkEnemyParaData_8017B8E4 lbl_805F5380 = {lbl_804C9490, 4};

const EnemyModelPartDesc s_smallWingParts[1] = {
    {3, -1},
};

BkWingSmallBase::BkWingSmallBase() : FlyerCommonBase(ENEMY_BK_WING_SMALL) {
    SetEnemy(this);
    fn_8019B4BC(&lbl_805F5380);
    m_status->SetPushOutEnabled(false);
    field_0x348 = RandomRange(8.0f, 12.0f);
}

BkWingSmallBase::~BkWingSmallBase() {}

ScoreId BkWingSmallBase::GetScoreId() {
    return SCORE_BK_WING_SMALL;
}

void BkWingSmallBase::CreateRender() {
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_resourceKey;
    unsigned int boneId = resources->GetBoneId(key, 4);
    u32 motionId = resources->GetMotionId(key, 6);
    m_render = EnemyRender::Create(key, EnemyModelDesc(s_smallWingParts, 1), boneId, motionId);
}

void BkWingSmallBase::UpdateDisplay(float dt) {
    EnemyDispCommon::UpdateDisplay(dt);
    if (IsDead() && !WasDead()) {
        PlayVoice(SE_EN065_BKFVOICE4);
    }
    if (m_enemy->IsInBoundary(m_enemy->m_control->GetTargetPosition())) {
        if ((field_0x348 -= dt) < 0.0f) {
            field_0x348 = RandomRange(8.0f, 12.0f);
            PlayVoice(SE_EN062_BKFVOICE1);
        }
    }
}

void BkWingSmallBase::PlayAppearEffect() {
    EnemyDispCommon::PlayAppearEffect();
    PlaySound(SE_EN059_BKFWARP);
}

void BkWingSmallBase::PlayDamageEffect(const Vector3 &position, const Vector3 &direction) {
    EnemyDispCommon::PlayDamageEffect(position, direction);
    PlaySound(SE_EN064_BKFVOICE3);
}

void BkWingSmallBase::ResetFromSetData(SetAdapter *owner) {
    LoadSetData(owner);
    SetDisplayPose(GetPosition(), GetRotation());
    m_control->ResetCtrl();
}

void BkWingSmallBase::LoadSetData(SetAdapter *owner) {
    TEnemySetBase::LoadSetData(owner);
    owner->GetParams(&m_setData, sizeof(m_setData));
    fn_80193790(&m_setData);
}

bool BkWingSmallBase::OnDisplayEvent(EnemyDisplayEvent *event) {
    if (EnemyDispCommon::OnDisplayEvent(event)) {
        return true;
    }
    switch (event->id) {
    case EnemyDisplayEvent::BK_WING_SMALL_FLAP:
        PlayLimitedSound(SE_EN060_BKFLYING);
        break;
    }
    return true;
}

int BkWingSmallBase::fn_8017E14C() const {
    return 0;
}

int BkWingSmallBase::fn_8017EE98() {
    return fn_8017E14C();
}

int BkWingSmallBase::fn_8019B4C8() {
    return fn_8017E14C();
}

int BkWingSmallBase::fn_8018019C() const {
    return 1;
}

int BkWingSmallBase::fn_8017FA78() {
    return 2;
}

int BkWingSmallBase::fn_8019B4D0() const {
    return 3;
}

int BkWingSmallBase::fn_80180C58() const {
    return 3;
}

void BkWingSmallBase::fn_80183AD4() {}

void BkWingSmallBase::fn_80183A58() {}

float BkWingSmallBase::fn_8019166C() {
    return 120.0f;
}

/* Label callback of the table's AppearType to AttackEnd entries (name inferred): returns an empty
 * label. */
const char *GetBkWingSmallParamLabel(GadgetParamCursor *cursor) {
    return "";
}

BkWingSmall::BkWingSmall(Task *parent, SetAdapter *owner)
    : EnemyTemplate<BkWingSmallBase, BkWingSmallAI>(parent, owner) {
    SetEnemy(this);
    m_name = s_name;
}

BkWingSmall::~BkWingSmall() {}

extern "C" void fn_8019130C() {
    ResourceManager *resources = ResourceManager::Instance();
    resources->Register(RESOURCE_BK_WING_SMALL,
                        new ResourceOneFile("enemy/BkWingSmallData.one", false));
}

extern "C" void fn_801912E4() {
    ResourceManager::Instance()->Remove(RESOURCE_BK_WING_SMALL);
}

void BkWingSmall::Create(SetAdapter *owner) {
    new BkWingSmall(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner);
}

GadgetParamInfo lbl_80533840[] = {
    {PARAM_SINGLE, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "AppearType", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetBkWingSmallParamLabel, 0},
    {PARAM_SINT32, "ActionType", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetBkWingSmallParamLabel, 0},
    {PARAM_SINT32, "", 0, 0, 8, 0.0f, 0.0f, 0.0f, GetBkWingSmallParamLabel, 0},
    {PARAM_SINGLE, "FloatWidth", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetBkWingSmallParamLabel, 0},
    {PARAM_SINGLE, "AttackStart", 0, 0, 0, 0.4f, 0.0f, 1.0f, GetBkWingSmallParamLabel, 0},
    {PARAM_SINGLE, "AttackEnd", 0, 0, 0, 0.6f, 0.0f, 1.0f, GetBkWingSmallParamLabel, 0},
    {PARAM_SINT32, "PathMirror", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo lbl_80533A98 = {
    "BK_WINGSMALL", fn_8019130C, fn_801912E4, BkWingSmall::Create, 0, 0, 0x8F, 2, 0, 5,
    lbl_80533840,
};

const char *BkWingSmall::s_name = "BkWingSmall";
