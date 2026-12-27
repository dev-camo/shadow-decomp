/* GadgetParticle::GadgetParticleCtrl, the particle emitters of a gadget model (USA (GUPE8P)
 * 0x8016690C-0x80168584). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/GadgetParticleCtrl.h"
#include "Game/EffectElement.h"
#include "Game/EffectManagerPJS.h"
#include "Game/ClumpUtility.h"
#include "Game/GadgetCommand.h"
#include "Game/GadgetStageData.h"
#include "rw/rpusrdat.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <cstring>

static const char *const s_attrPtclCategory = "ATTR_PTCL.PTCLCATEGORY";
static const char *const s_attrPtclId = "ATTR_PTCL.PTCLID";
static const char *const s_attrPtclFlag = "ATTR_PTCL.PTCLFLAG";
static const char *const s_attrId = "ATTR_ID.ATTR_ID";

namespace GadgetParticle {

/* Copies the frame's local-to-world matrix into the emitter's matrix, transposed to rows (an inline
 * helper inferred from the identical copies in the callback, Play and Update). */
static inline void copyFrameMatrix(Matrix34 &matrix, RwFrame *frame) {
    const RwMatrix *ltm = RwFrameGetLTM(frame);
    matrix.values[0][0] = ltm->right.x;
    matrix.values[0][1] = ltm->up.x;
    matrix.values[0][2] = ltm->at.x;
    matrix.values[0][3] = ltm->pos.x;
    matrix.values[1][0] = ltm->right.y;
    matrix.values[1][1] = ltm->up.y;
    matrix.values[1][2] = ltm->at.y;
    matrix.values[1][3] = ltm->pos.y;
    matrix.values[2][0] = ltm->right.z;
    matrix.values[2][1] = ltm->up.z;
    matrix.values[2][2] = ltm->at.z;
    matrix.values[2][3] = ltm->pos.z;
}

/* Adds an emitter for atomic when its geometry has the category, id and flag user data, and hides
 * the atomic without EMITTER_VISIBLE (an RpAtomicCallBack; data is the vector of the emitters; name
 * inferred). */
static RpAtomic *AddEmitter(RpAtomic *atomic, void *data) {
    std::vector<ParticleEmitter> *emitters = static_cast<std::vector<ParticleEmitter> *>(data);
    if (emitters != 0) {
        ParticleEmitter emitter;
        RpGeometry *geometry = atomic->geometry;
        if (geometry != 0) {
            int count = RpGeometryGetUserDataArrayCount(geometry);
            for (int i = 0; i < count; i++) {
                RpUserDataArray *array = RpGeometryGetUserDataArray(geometry, i);
                if (array == 0) {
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
                copyFrameMatrix(emitter.matrix, frame);
                emitter.frame = frame;
                emitters->push_back(emitter);
            }
        }
    }
    return atomic;
}

GadgetParticleCtrl::GadgetParticleCtrl(RpClump *clump) {
    if (clump != 0) {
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
        if (effect && it->frame != 0) {
            copyFrameMatrix(it->matrix, it->frame);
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
            element = PlayStageEffect(&position, &direction, it->id);
            break;
        case CATEGORY_COMMON:
            element = PlayCommonEffect(&position, &direction, it->id);
            break;
        }
        boost::shared_ptr<Effect::System::EffectElement> effect = element.lock();
        if (effect) {
            copyFrameMatrix(it->matrix, it->frame);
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
            it->element = PlayStageEffect(&position, &direction, it->id);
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
            it->element = PlayStageEffect(&position, &direction, it->id);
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
            it->element = PlayStageEffect(&position, &direction, it->id);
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

void ParticleEmitter::Stop() {
    if (!element.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect = element.lock();
        if (effect) {
            effect->RequestStop();
            element.reset();
        }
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

void ParticleEmitter::Deactivate() {
    if (!element.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect = element.lock();
        if (effect) {
            effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
            element.reset();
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
            effect->SetFlags(Effect::System::ELEMENT_HIDDEN);
        }
    }
}

void GadgetParticleCtrl::Show() {
    for (std::vector<ParticleEmitter>::iterator it = m_emitters.begin(); it != m_emitters.end();
         ++it) {
        if (boost::shared_ptr<Effect::System::EffectElement> effect = it->element.lock()) {
            effect->ClearFlags(Effect::System::ELEMENT_HIDDEN);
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
