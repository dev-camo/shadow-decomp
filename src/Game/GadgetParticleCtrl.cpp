/* GadgetParticle::GadgetParticleCtrl, the particle emitters of a gadget model (USA (GUPE8P)
 * 0x8016690C-0x80168584). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/GadgetParticleCtrl.h"
#include "Game/EffectElement.h"
#include "Game/EffectManagerPJS.h"
#include "Game/fn_80038E84.h"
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

/* Copies the frame's local-to-world matrix into the entry's matrix, transposed to rows (an inline
 * helper inferred from the identical copies in the callback, fn_80167448 and fn_8016761C). */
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

/* Adds an entry for atomic when its geometry carries the category, id and flag user data, and hides
 * the atomic unless bit 1 of the flag is set (an RpAtomicCallBack; data is the entry vector). */
static RpAtomic *fn_80167944(RpAtomic *atomic, void *data) {
    std::vector<UnkParticleEntry> *entries = static_cast<std::vector<UnkParticleEntry> *>(data);
    if (entries != 0) {
        UnkParticleEntry entry;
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
                    entry.category = fn_80452C88(array, 0);
                } else if (fn_80452C80(array) == rpINTUSERDATA &&
                           strcmp(RpUserDataArrayGetName(array), s_attrPtclId) == 0) {
                    entry.id = fn_80452C88(array, 0);
                } else if (fn_80452C80(array) == rpINTUSERDATA &&
                           strcmp(RpUserDataArrayGetName(array), s_attrPtclFlag) == 0) {
                    entry.flag = fn_80452C88(array, 0);
                } else if (fn_80452C80(array) == rpINTUSERDATA &&
                           strcmp(RpUserDataArrayGetName(array), s_attrId) == 0) {
                    entry.attrId = fn_80452C88(array, 0);
                }
            }
            bool incomplete = entry.category == -1 || entry.id == -1 || entry.flag == -1;
            if (!incomplete) {
                if (!(entry.flag & 2)) {
                    RwUInt32 flags = atomic->object.flags & ~rpATOMICRENDER;
                    flags |= lbl_805F1A88;
                    atomic->object.flags = flags;
                }
                RwFrame *frame = static_cast<RwFrame *>(atomic->object.parent);
                copyFrameMatrix(entry.matrix, frame);
                entry.frame = frame;
                entries->push_back(entry);
            }
        }
    }
    return atomic;
}

GadgetParticleCtrl::GadgetParticleCtrl(RpClump *clump) {
    if (clump != 0) {
        RpClumpForAllAtomics(clump, fn_80167944, &m_entries);
    }
}

GadgetParticleCtrl::~GadgetParticleCtrl() {
    for (std::vector<UnkParticleEntry>::iterator it = m_entries.begin(); it != m_entries.end();
         ++it) {
        it->fn_80166D90();
    }
    m_entries.clear();
}

void GadgetParticleCtrl::fn_8016761C(float dt) {
    for (std::vector<UnkParticleEntry>::iterator it = m_entries.begin(); it != m_entries.end();
         ++it) {
        if (!(it->flag & 4)) {
            continue;
        }
        boost::shared_ptr<Effect::System::EffectElement> effect = it->element.lock();
        if (effect && it->frame != 0) {
            copyFrameMatrix(it->matrix, it->frame);
            fn_80425E68(effect.get(), it->matrix);
        }
    }
}

void GadgetParticleCtrl::fn_80167448(int attrId) {
    for (std::vector<UnkParticleEntry>::iterator it = m_entries.begin(); it != m_entries.end();
         ++it) {
        if (it->flag & 1) {
            continue;
        }
        if (attrId != -1 && attrId != it->attrId) {
            continue;
        }
        Vector3 position(0.0f, 0.0f, 0.0f);
        Vector3 direction(0.0f, 0.0f, -1.0f);
        boost::weak_ptr<Effect::System::EffectElement> element;
        switch (it->category) {
        case 0:
            element = fn_80168C48(&position, &direction, it->id);
            break;
        case 1:
            element = fn_8015D7DC(&position, &direction, it->id);
            break;
        }
        boost::shared_ptr<Effect::System::EffectElement> effect = element.lock();
        if (effect) {
            copyFrameMatrix(it->matrix, it->frame);
            fn_80425E68(effect.get(), it->matrix);
        } else {
            Effect::PJS::EffectManagerPJS::Instance();
        }
    }
}

void GadgetParticleCtrl::fn_801672E4(int attrId) {
    for (std::vector<UnkParticleEntry>::iterator it = m_entries.begin(); it != m_entries.end();
         ++it) {
        if (attrId != -1 && attrId != it->attrId) {
            continue;
        }
        if (!it->element.expired()) {
            continue;
        }
        Vector3 position(0.0f, 0.0f, 0.0f);
        Vector3 direction(0.0f, 0.0f, -1.0f);
        switch (it->category) {
        case 0:
            it->element = fn_80168C48(&position, &direction, it->id);
            break;
        case 1:
            it->element = fn_8015D7DC(&position, &direction, it->id);
            break;
        }
        boost::shared_ptr<Effect::System::EffectElement> effect = it->element.lock();
        if (effect) {
            fn_80425E68(effect.get(), it->matrix);
            it->flag |= 4;
        } else {
            Effect::PJS::EffectManagerPJS::Instance();
        }
    }
}

void GadgetParticleCtrl::fn_80167180(int attrId) {
    for (std::vector<UnkParticleEntry>::iterator it = m_entries.begin(); it != m_entries.end();
         ++it) {
        if (!(it->flag & 1)) {
            continue;
        }
        if (attrId != -1 && attrId != it->attrId) {
            continue;
        }
        if (!it->element.expired()) {
            continue;
        }
        Vector3 position(0.0f, 0.0f, 0.0f);
        Vector3 direction(0.0f, 0.0f, -1.0f);
        switch (it->category) {
        case 0:
            it->element = fn_80168C48(&position, &direction, it->id);
            break;
        case 1:
            it->element = fn_8015D7DC(&position, &direction, it->id);
            break;
        }
        boost::shared_ptr<Effect::System::EffectElement> effect = it->element.lock();
        if (effect) {
            fn_80425E68(effect.get(), it->matrix);
        } else {
            Effect::PJS::EffectManagerPJS::Instance();
        }
    }
}

void GadgetParticleCtrl::fn_80167010(int attrId) {
    for (std::vector<UnkParticleEntry>::iterator it = m_entries.begin(); it != m_entries.end();
         ++it) {
        if (!(it->flag & 1)) {
            continue;
        }
        if (attrId != -1 && attrId != it->attrId) {
            continue;
        }
        if (!it->element.expired()) {
            continue;
        }
        Vector3 position(0.0f, 0.0f, 0.0f);
        Vector3 direction(0.0f, 0.0f, -1.0f);
        switch (it->category) {
        case 0:
            it->element = fn_80168C48(&position, &direction, it->id);
            break;
        case 1:
            it->element = fn_8015D7DC(&position, &direction, it->id);
            break;
        }
        boost::shared_ptr<Effect::System::EffectElement> effect = it->element.lock();
        if (effect) {
            fn_80425E68(effect.get(), it->matrix);
            it->flag |= 4;
        } else {
            Effect::PJS::EffectManagerPJS::Instance();
        }
    }
}

void GadgetParticleCtrl::fn_80166FDC(RpClump *clump) {
    RpClumpForAllAtomics(clump, fn_80167944, &m_entries);
}

void GadgetParticleCtrl::fn_80166F88() {
    for (std::vector<UnkParticleEntry>::iterator it = m_entries.begin(); it != m_entries.end();
         ++it) {
        it->fn_80166EE8();
    }
}

void UnkParticleEntry::fn_80166EE8() {
    if (!element.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect = element.lock();
        if (effect) {
            effect->RequestStop();
            element.reset();
        }
    }
}

void GadgetParticleCtrl::fn_80166E84(int attrId) {
    for (std::vector<UnkParticleEntry>::iterator it = m_entries.begin(); it != m_entries.end();
         ++it) {
        if (it->attrId == attrId) {
            it->fn_80166EE8();
        }
    }
}

void GadgetParticleCtrl::fn_80166E20(int attrId) {
    for (std::vector<UnkParticleEntry>::iterator it = m_entries.begin(); it != m_entries.end();
         ++it) {
        if (it->attrId == attrId) {
            it->fn_80166D90();
        }
    }
}

void UnkParticleEntry::fn_80166D90() {
    if (!element.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect = element.lock();
        if (effect) {
            effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
            element.reset();
        }
    }
}

void GadgetParticleCtrl::fn_80166D14() {
    for (std::vector<UnkParticleEntry>::iterator it = m_entries.begin(); it != m_entries.end();
         ++it) {
        it->fn_80166D90();
    }
    m_entries.clear();
}

void GadgetParticleCtrl::fn_80166C70() {
    for (std::vector<UnkParticleEntry>::iterator it = m_entries.begin(); it != m_entries.end();
         ++it) {
        if (boost::shared_ptr<Effect::System::EffectElement> effect = it->element.lock()) {
            effect->SetFlags(Effect::System::ELEMENT_FLAG_8);
        }
    }
}

void GadgetParticleCtrl::fn_80166B70() {
    for (std::vector<UnkParticleEntry>::iterator it = m_entries.begin(); it != m_entries.end();
         ++it) {
        if (boost::shared_ptr<Effect::System::EffectElement> effect = it->element.lock()) {
            effect->ClearFlags(Effect::System::ELEMENT_FLAG_8);
        }
    }
}

} // namespace GadgetParticle

boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> fn_80166AF4(void) {
    boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> ctrl =
        boost::shared_ptr<GadgetParticle::GadgetParticleCtrl>(
            new GadgetParticle::GadgetParticleCtrl(0));
    return ctrl;
}

boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> fn_8016690C(RpClump *clump) {
    boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> ctrl =
        boost::shared_ptr<GadgetParticle::GadgetParticleCtrl>(
            new GadgetParticle::GadgetParticleCtrl(clump));
    return ctrl;
}
