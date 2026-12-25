/* ArtWork::Ornament, from RTTI. Original source filename is unknown. */
#include "Game/Ornament.h"
#include "Game/CrashInfoCtrl.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetModelInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceManager.h"
#include "Game/UnkResource_80012700.h"
#include "Game/AudioManager.h"
#include "Game/GadgetParticleCtrl.h"
#include "Game/ResourceRequest.h"
#include "Game/MotionControl.h"
#include "Game/TaskManager.h"
#include "boost/weak_ptr.hpp"

const char *ArtWork::Ornament::s_name = "Ornament";

ArtWork::Ornament::Ornament(Task *parent, SetAdapter *owner, const char *fileName)
    : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_params, sizeof(m_params));
    m_charInfo = fn_8015CD90(0x77, 4);
    field_0x50 = m_params.model;
    m_model = fn_8015F800(RESOURCE_STAGE_GADGET, fileName);
    m_resource = static_cast<UnkResource_80012700 *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, fileName));
    if (!GadgetBuilder::fn_80208BB8(m_resource, m_params.model)) {
        MarkError();
        Deactivate();
        Finish();
        return;
    }

    m_crashInfo = GadgetBuilder::fn_80208978(m_resource, m_params.model);
    m_model->CreateModel(m_crashInfo->fn_802087D8(), 0);
    const char *recordName = m_crashInfo->fn_802087D8();
    const char *secondaryName = m_crashInfo->fn_802087BC();
    if (m_model->SetupMotion(recordName)) {
        m_model->fn_8015FF60();
        m_model->fn_80160960(recordName, 1);
        field_0x88 = true;
        if (secondaryName != 0) {
            m_model->EnableCollisionSetting(secondaryName, boost::weak_ptr<CharInfo>(m_charInfo),
                                            recordName);
        }
    } else {
        field_0x88 = false;
        if (secondaryName != 0) {
            m_model->EnableCollisionSetting(secondaryName, boost::weak_ptr<CharInfo>(m_charInfo));
        }
    }
    fn_800E5BB8(m_owner);
    fn_800E5B18();
    SetName(fn_801626D8(m_model.get()));
}

ArtWork::Ornament::~Ornament() {
    m_target.reset();
    m_sound.Stop();
}

void ArtWork::Ornament::UpdateBody(float dt) {
    if (m_model.get() != 0) {
        m_model->fn_80162FB0(dt);
    }
    if (m_target.get() != 0) {
        m_target->fn_8016761C(dt);
    }
    switch (m_state) {
    case 0: {
        m_state = 1;
        if (m_model.get() != 0) {
            m_target = fn_80166AF4();
            UnkWeakHolder_800CC6C8 target;
            target.ptr = m_target;
            m_model->fn_8015FA78(fn_80169D00, &target);
        }
        if (m_target.get() != 0) {
            m_target->PlayRefExternal(-1);
        }
        const char *recordName = m_crashInfo->fn_802087D8();
        UnkResourceRecord_80208848 *record = fn_80208888(m_resource, recordName);
        if (record != 0) {
            Vector3 position(record->field_0x10, record->field_0x14, record->field_0x18);
            position += m_charInfo->m_position;
            m_sound = PlayLoopAt(static_cast<u16>(record->field_0x8), &position, this);
        }
        break;
    }
    case 1:
        if (field_0x88) {
            boost::shared_ptr<_stMtnPlayWork> motion =
                m_model->fn_801601A0(m_crashInfo->fn_802087D8()).lock();
            if (motion.get() != 0) {
                _stMtnPlayWork *control = motion.get();
                unsigned short eventId;
                void *payload;
                while (stMtnGetEvent(control, 0, &eventId, &payload, 0)) {
                    if (eventId == 0x5001) {
                        u32 *sound = static_cast<u32 *>(payload);
                        AudioManager::Instance()->Play(static_cast<u16>(*sound),
                                                       &m_charInfo->m_position, 0,
                                                       SE_OPTION_POSITION);
                    }
                    control = 0;
                }
            }
        }
        break;
    case 2:
        /* Nothing in this file stores 2, but the original switch emits a case for it. */
        break;
    }
    fn_800E5B18();
}

void ArtWork::Ornament::ResetFromOwner(SetAdapter *owner) {
    int previousModel = m_params.model;
    fn_800E5BB8(owner);
    fn_800E5B18();
    if (m_model.get() != 0) {
        if (m_params.model != previousModel) {
            m_target.reset();
            m_sound.Stop();
            m_model->fn_80161880();
            m_model->fn_801604FC();
            m_model->fn_80162804();
            m_crashInfo.reset();
            if (!GadgetBuilder::fn_80208BB8(m_resource, m_params.model)) {
                return;
            }
            m_crashInfo = GadgetBuilder::fn_80208978(m_resource, m_params.model);
            field_0x50 = m_params.model;
            m_model->CreateModel(m_crashInfo->fn_802087D8(), 0);
            const char *recordName = m_crashInfo->fn_802087D8();
            const char *secondaryName = m_crashInfo->fn_802087BC();
            if (m_model->SetupMotion(recordName)) {
                m_model->fn_8015FF60();
                m_model->fn_80160960(recordName, 1);
                if (secondaryName != 0) {
                    m_model->EnableCollisionSetting(
                        secondaryName, boost::weak_ptr<CharInfo>(m_charInfo), recordName);
                }
            } else if (secondaryName != 0) {
                m_model->EnableCollisionSetting(secondaryName,
                                                boost::weak_ptr<CharInfo>(m_charInfo));
            }
        }
        m_model->fn_80162EF4();
        m_model->fn_8016108C();
    }
}

void ArtWork::Ornament::fn_800E5BB8(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_state = 0;
}

void ArtWork::Ornament::fn_800E5B18() {
    if (m_model.get() != 0) {
        Matrix34 matrix;
        matrix = lbl_805E0720;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        matrix.Scale(m_params.scaleX, m_params.scaleY, m_params.scaleZ);
        m_model->fn_801633DC(&matrix);
    }
}

extern "C" void fn_800E5AEC() {
    RequestResource("ARTISTWORK.BIN", REQUEST_BIN);
}
extern "C" void fn_800E5AE8() {}
extern "C" void fn_800E5A88(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(11);
    new ArtWork::Ornament(parent, owner, "ARTISTWORK.BIN");
}
extern "C" void fn_800E5A5C() {
    RequestResource("ARTWORKZONE.BIN", REQUEST_BIN);
}
extern "C" void fn_800E5A58() {}
extern "C" void fn_800E59F8(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(11);
    new ArtWork::Ornament(parent, owner, "ARTWORKZONE.BIN");
}

static GadgetParamInfo s_paramInfo[] = {
    {1, "model", 0, 0xFFFF0000, 0x10000, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {4, "scale X", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "scale Y", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "scale Z", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {0, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0},
};
GadgetTypeInfo lbl_80524490 = {
    "ART WORK", fn_800E5AEC, fn_800E5AE8, fn_800E5A88, 0, 0, 0x2588, 1, 0, 10, s_paramInfo,
};
GadgetTypeInfo lbl_805244B4 = {
    "ART WORK ZONE", fn_800E5A5C, fn_800E5A58, fn_800E59F8, 0, 0, 0x2590, 1, 0, 10, s_paramInfo,
};
