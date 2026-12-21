/* TTextureChange (class name from RTTI at USA (GUPE8P) 0x804ABE28; USA .text
 * 0x8004F0A4..0x8004F930). Definitions are in reverse address order because the compiler emits
 * them in reverse definition order. */
#include "Game/TTextureChange.h"
#include "Game/UnkManager_80013BC4.h"
#include "Game/UnkFileManager_800371D8.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <cstdio>
#include <cstring>

UnkHandle_80039ED4 TTextureChange::Create(UnkTextureAnimDesc_8004F22C *descs, int count,
                                          const char *name, Task *parent) {
    if (parent != NULL) {
        return *(new TTextureChange(parent, descs, count, name))->fn_80039ED4();
    }
    return *(new TTextureChange(fn_801EB304(fn_8001C4F8(), 3), descs, count, name))->fn_80039ED4();
}

TTextureChange::TTextureChange(Task *parent, UnkTextureAnimDesc_8004F22C *descs, int count,
                               const char *name)
    : Task(parent) {
    m_taskName = std::string("Texture Change : ") + name + std::string(" : ") +
                 descs->holder->data->baseName;
    m_name = m_taskName.c_str();
    fn_80045A64(*this);
    Setup(descs, count);
}

TTextureChange::~TTextureChange() {
    ReleaseEntries();
    fn_800459CC(*this);
}

void TTextureChange::Update(float dt) {
    m_time += 60.0f * dt;
    for (int i = 0; i < m_entryCount; i++) {
        ApplyEntry(i);
    }
}

/* Residual (NonMatching, 4/80 words in Setup): after fn_80049B90 the original emits
 * `li r22, 0; stw r3, 0xc(r30); mr r23, r22; li r24, 0`, reusing j's zero initializer (r22) for
 * the j*8 frame offset (r23) while keeping `li r24, 0` for j*4, which also schedules `li r22, 0`
 * ahead of `stw r3, 0xc(r30)`. Here MWCC emits `stw r3, 0xc(r30); li r22, 0; li r24, 0; li r23, 0`
 * because a plain local loop counter is not eligible for `li` value-numbering reuse; extracting
 * the inner loop into an inline helper makes the counter a compiler temporary and reproduces all
 * 80/80 instructions across USA (GUPE8P), Japan (GUPJ8P), and PAL (GUPP8P), but no out-of-line
 * copy or second expansion has been found, so the loop stays inline here. All other 14/15
 * functions match 100%, and data sections differ only by dead weak-copy material. */
bool TTextureChange::Setup(UnkTextureAnimDesc_8004F22C *descs, int count) {
    m_entryCount = 0;
    m_time = 0.0f;
    memset(m_entries, 0, sizeof(m_entries));

    RwTexDictionary *dict;
    UnkTextureAnimEntry_8004F0A4 *entry;
    int i;
    int j;

    for (i = 0; i < count; i++) {
        UnkTextureAnimDesc_8004F22C *desc = &descs[i];
        entry = &m_entries[m_entryCount];
        entry->material = desc->material;
        dict = fn_8048D0D8();
        if (dict != NULL) {
            RwTexture *baseTex = fn_8048CFFC(dict, desc->holder->data->baseName);
            if (baseTex != NULL) {
                entry->data = desc->holder->data;
                entry->baseTexture = baseTex;
                entry->textures = static_cast<RwTexture **>(
                    fn_80049B90(entry->data->frameCount * sizeof(RwTexture *), 2));
                for (j = 0; j < entry->data->frameCount; j++) {
                    char texName[0x40];
                    sprintf(texName, "%s.%d", entry->data->prefix,
                            reinterpret_cast<UnkTextureAnimFrame_8004F0A4 *>(entry->data + 1)[j]
                                .textureIndex);
                    entry->textures[j] = fn_8048CFFC(dict, texName);
                }
                m_entryCount++;
            }
        }
    }
    return true;
}

void TTextureChange::ReleaseEntries() {
    for (int i = 0; i < m_entryCount; i++) {
        if (m_entries[i].textures != NULL) {
            fn_80049B34(m_entries[i].textures);
        }
    }
}

void TTextureChange::ApplyEntry(int index) {
    UnkTextureAnimEntry_8004F0A4 *entry = &m_entries[index];
    int frame = CalcFrameIndex(entry);
    if (frame >= 0 && frame != entry->currentFrame) {
        fn_8045B270(entry->material, entry->textures[frame]);
        entry->currentFrame = frame;
    }
}

int TTextureChange::CalcFrameIndex(UnkTextureAnimEntry_8004F0A4 *entry) {
    int i;
    UnkTextureAnimData_8004F0A4 *data = entry->data;
    UnkTextureAnimFrame_8004F0A4 *frames =
        reinterpret_cast<UnkTextureAnimFrame_8004F0A4 *>(data + 1);
    float t;
    if (lbl_805E39A0 >= 0.0f) {
        t = lbl_805E39A0;
    } else {
        t = m_time;
    }
    int cycles = static_cast<int>(t / static_cast<float>(data->totalTime));
    t -= static_cast<float>(data->totalTime * cycles);
    for (i = 0; i < data->frameCount; i++) {
        if (t < static_cast<float>(frames[i].time)) {
            break;
        }
    }
    return i - 1;
}
