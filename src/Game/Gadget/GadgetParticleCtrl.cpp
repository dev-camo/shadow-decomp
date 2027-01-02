/* GadgetParticle::GadgetParticleCtrl, the particle emitters of a gadget model (USA (GUPE8P)
 * 0x8016690C-0x80168584). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectManagerPJS.h"
#include "Game/System/ClumpUtility.h"
#include "Game/Gadget/GadgetCommonData.h"
#include "Game/Gadget/GadgetStageData.h"
#include "Game/Math/ToRwMatrix.h"
#include "rw/rpusrdat.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <cstring>

static const char *const s_attrPtclCategory = "ATTR_PTCL.PTCLCATEGORY";
static const char *const s_attrPtclId = "ATTR_PTCL.PTCLID";
static const char *const s_attrPtclFlag = "ATTR_PTCL.PTCLFLAG";
static const char *const s_attrId = "ATTR_ID.ATTR_ID";

namespace GadgetParticle {

/* GadgetParticleCtrl's functions are the only callers of these two. The PS2 release (SLUS-21261)
 * expands them there and has no copies. */
inline void ParticleEmitter::Deactivate() {
    if (!element.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect = element.lock();
        if (effect) {
            effect->Deactivate();
            element.reset();
        }
    }
}

inline void ParticleEmitter::Stop() {
    if (!element.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect = element.lock();
        if (effect) {
            effect->RequestStop();
            element.reset();
        }
    }
}

/* Adds an emitter for atomic when its geometry has the category, id and flag user data, and hides
 * the atomic without EMITTER_VISIBLE (an RpAtomicCallBack; data is the vector of the emitters; name
 * inferred). */
static RpAtomic *AddEmitter(RpAtomic *atomic, void *data) {
    std::vector<ParticleEmitter> *emitters = static_cast<std::vector<ParticleEmitter> *>(data);
    if (emitters) {
        ParticleEmitter emitter;
        RpGeometry *geometry = atomic->geometry;
        if (geometry) {
            int count = RpGeometryGetUserDataArrayCount(geometry);
            for (int i = 0; i < count; i++) {
                RpUserDataArray *array = RpGeometryGetUserDataArray(geometry, i);
                if (!array) {
                    continue;
                }
                if (fn_80452C80(array) == rpINTUSERDATA &&
                    strcmp(RpUserDataArrayGetName(array), s_attrPtclCategory) == 0) {
                    emitter.category = fn_80452C88(array, 0);
                } else if (fn_80452C80(array) == rpINTUSERDATA &&
                           strcmp(RpUserDataArrayGetName(array), s_attrPtclId) == 0) {
                    emitter.id = fn_80452C88(array, 0);
                } else if (fn_80452C80(array) == rpINTUSERDATA &&
                           strcmp(RpUserDataArrayGetName(array), s_attrPtclFlag) == 0) {
                    emitter.flag = fn_80452C88(array, 0);
                } else if (fn_80452C80(array) == rpINTUSERDATA &&
                           strcmp(RpUserDataArrayGetName(array), s_attrId) == 0) {
                    emitter.num = fn_80452C88(array, 0);
                }
            }
            bool incomplete = emitter.category == -1 || emitter.id == -1 || emitter.flag == -1;
            if (!incomplete) {
                if (!(emitter.flag & EMITTER_VISIBLE)) {
                    RwUInt32 flags = RpAtomicGetFlags(atomic) & ~rpATOMICRENDER;
                    flags |= g_atomicFlagRenderLocked;
                    RpAtomicSetFlags(atomic, flags);
                }
                RwFrame *frame = RpAtomicGetFrame(atomic);
                ToMatrix34(&emitter.matrix, RwFrameGetLTM(frame));
                emitter.frame = frame;
                emitters->push_back(emitter);
            }
        }
    }
    return atomic;
}

GadgetParticleCtrl::GadgetParticleCtrl(RpClump *clump) {
    if (clump) {
        RpClumpForAllAtomics(clump, AddEmitter, &m_emitters);
    }
}

GadgetParticleCtrl::~GadgetParticleCtrl() {
    for (std::vector<ParticleEmitter>::iterator it = m_emitters.begin(); it != m_emitters.end();
         ++it) {
        it->Deactivate();
    }
    m_emitters.clear();
}

void GadgetParticleCtrl::Update(float dt) {
    for (std::vector<ParticleEmitter>::iterator it = m_emitters.begin(); it != m_emitters.end();
         ++it) {
        if (!(it->flag & EMITTER_FOLLOWS_FRAME)) {
            continue;
        }
        boost::shared_ptr<Effect::System::EffectElement> effect = it->element.lock();
        if (effect && it->frame) {
            RwMatrix *ltm = RwFrameGetLTM(it->frame);
            ToMatrix34(&it->matrix, ltm);
            effect->SetBaseMatrix(it->matrix);
        }
    }
}

void GadgetParticleCtrl::Play(int num) {
    for (std::vector<ParticleEmitter>::iterator it = m_emitters.begin(); it != m_emitters.end();
         ++it) {
        if (it->flag & EMITTER_EXTERNAL) {
            continue;
        }
        if (num != -1 && num != it->num) {
            continue;
        }
        Vector3 position(0.0f, 0.0f, 0.0f);
        Vector3 direction(0.0f, 0.0f, -1.0f);
        boost::weak_ptr<Effect::System::EffectElement> element;
        switch (it->category) {
        case CATEGORY_STAGE:
            element = PlayStageEffect(position, direction, it->id);
            break;
        case CATEGORY_COMMON:
            element = PlayCommonEffect(&position, &direction, it->id);
            break;
        }
        boost::shared_ptr<Effect::System::EffectElement> effect = element.lock();
        if (effect) {
            RwMatrix *ltm = RwFrameGetLTM(it->frame);
            ToMatrix34(&it->matrix, ltm);
            effect->SetBaseMatrix(it->matrix);
        } else {
            Effect::PJS::EffectManagerPJS::Instance();
        }
    }
}

void GadgetParticleCtrl::PlayRef(int num) {
    for (std::vector<ParticleEmitter>::iterator it = m_emitters.begin(); it != m_emitters.end();
         ++it) {
        if (num != -1 && num != it->num) {
            continue;
        }
        if (!it->element.expired()) {
            continue;
        }
        Vector3 position(0.0f, 0.0f, 0.0f);
        Vector3 direction(0.0f, 0.0f, -1.0f);
        switch (it->category) {
        case CATEGORY_STAGE:
            it->element = PlayStageEffect(position, direction, it->id);
            break;
        case CATEGORY_COMMON:
            it->element = PlayCommonEffect(&position, &direction, it->id);
            break;
        }
        boost::shared_ptr<Effect::System::EffectElement> effect = it->element.lock();
        if (effect) {
            effect->SetBaseMatrix(it->matrix);
            it->flag |= EMITTER_FOLLOWS_FRAME;
        } else {
            Effect::PJS::EffectManagerPJS::Instance();
        }
    }
}

void GadgetParticleCtrl::PlayExternal(int num) {
    for (std::vector<ParticleEmitter>::iterator it = m_emitters.begin(); it != m_emitters.end();
         ++it) {
        if (!(it->flag & EMITTER_EXTERNAL)) {
            continue;
        }
        if (num != -1 && num != it->num) {
            continue;
        }
        if (!it->element.expired()) {
            continue;
        }
        Vector3 position(0.0f, 0.0f, 0.0f);
        Vector3 direction(0.0f, 0.0f, -1.0f);
        switch (it->category) {
        case CATEGORY_STAGE:
            it->element = PlayStageEffect(position, direction, it->id);
            break;
        case CATEGORY_COMMON:
            it->element = PlayCommonEffect(&position, &direction, it->id);
            break;
        }
        boost::shared_ptr<Effect::System::EffectElement> effect = it->element.lock();
        if (effect) {
            effect->SetBaseMatrix(it->matrix);
        } else {
            Effect::PJS::EffectManagerPJS::Instance();
        }
    }
}

void GadgetParticleCtrl::PlayRefExternal(int num) {
    for (std::vector<ParticleEmitter>::iterator it = m_emitters.begin(); it != m_emitters.end();
         ++it) {
        if (!(it->flag & EMITTER_EXTERNAL)) {
            continue;
        }
        if (num != -1 && num != it->num) {
            continue;
        }
        if (!it->element.expired()) {
            continue;
        }
        Vector3 position(0.0f, 0.0f, 0.0f);
        Vector3 direction(0.0f, 0.0f, -1.0f);
        switch (it->category) {
        case CATEGORY_STAGE:
            it->element = PlayStageEffect(position, direction, it->id);
            break;
        case CATEGORY_COMMON:
            it->element = PlayCommonEffect(&position, &direction, it->id);
            break;
        }
        boost::shared_ptr<Effect::System::EffectElement> effect = it->element.lock();
        if (effect) {
            effect->SetBaseMatrix(it->matrix);
            it->flag |= EMITTER_FOLLOWS_FRAME;
        } else {
            Effect::PJS::EffectManagerPJS::Instance();
        }
    }
}

void GadgetParticleCtrl::AddClump(RpClump *clump) {
    RpClumpForAllAtomics(clump, AddEmitter, &m_emitters);
}

void GadgetParticleCtrl::Stop() {
    for (std::vector<ParticleEmitter>::iterator it = m_emitters.begin(); it != m_emitters.end();
         ++it) {
        it->Stop();
    }
}

void GadgetParticleCtrl::Stop(int num) {
    for (std::vector<ParticleEmitter>::iterator it = m_emitters.begin(); it != m_emitters.end();
         ++it) {
        if (it->num == num) {
            it->Stop();
        }
    }
}

void GadgetParticleCtrl::Deactivate(int num) {
    for (std::vector<ParticleEmitter>::iterator it = m_emitters.begin(); it != m_emitters.end();
         ++it) {
        if (it->num == num) {
            it->Deactivate();
        }
    }
}

void GadgetParticleCtrl::Clear() {
    for (std::vector<ParticleEmitter>::iterator it = m_emitters.begin(); it != m_emitters.end();
         ++it) {
        it->Deactivate();
    }
    m_emitters.clear();
}

void GadgetParticleCtrl::Hide() {
    for (std::vector<ParticleEmitter>::iterator it = m_emitters.begin(); it != m_emitters.end();
         ++it) {
        if (boost::shared_ptr<Effect::System::EffectElement> effect = it->element.lock()) {
            effect->Hide();
        }
    }
}

void GadgetParticleCtrl::Show() {
    for (std::vector<ParticleEmitter>::iterator it = m_emitters.begin(); it != m_emitters.end();
         ++it) {
        if (boost::shared_ptr<Effect::System::EffectElement> effect = it->element.lock()) {
            effect->Show();
        }
    }
}

} // namespace GadgetParticle

boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> CreateGadgetParticleCtrl(void) {
    boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> ctrl =
        boost::shared_ptr<GadgetParticle::GadgetParticleCtrl>(
            new GadgetParticle::GadgetParticleCtrl(0));
    return ctrl;
}

boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> CreateGadgetParticleCtrl(RpClump *clump) {
    boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> ctrl =
        boost::shared_ptr<GadgetParticle::GadgetParticleCtrl>(
            new GadgetParticle::GadgetParticleCtrl(clump));
    return ctrl;
}
