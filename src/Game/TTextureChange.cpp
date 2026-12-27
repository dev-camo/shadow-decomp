/* TTextureChange (class name from RTTI at USA (GUPE8P) 0x804ABE28; USA .text
 * 0x8004F0A4..0x8004F930). Definitions are in reverse address order because the compiler emits
 * them in reverse definition order. */
#include "Game/TTextureChange.h"
#include "Game/TTextureChangeManager.h"
#include "Game/AllocateMemory.h"
#include "Game/TaskManager.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <cstdio>
#include <cstring>

UnkHandle_80039ED4 TTextureChange::Create(UnkTextureAnimDesc_8004F22C *descs, int count,
                                          const char *name, Task *parent) {
    if (parent != NULL) {
        return *(new TTextureChange(parent, descs, count, name))->fn_80039ED4();
    }
    return *(new TTextureChange(TaskManager::Instance()->GetTaskRoot(TaskRoot::Scene), descs, count,
                                name))
                ->fn_80039ED4();
}

TTextureChange::TTextureChange(Task *parent, UnkTextureAnimDesc_8004F22C *descs, int count,
                               const char *name)
    : Task(parent) {
    m_taskName = std::string("Texture Change : ") + name + std::string(" : ") +
                 descs->holder->data->originalTextureName;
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

bool TTextureChange::Setup(UnkTextureAnimDesc_8004F22C *descs, int count) {
    m_entryCount = 0;
    m_time = 0.0f;
    memset(m_entries, 0, sizeof(m_entries));
    for (int i = 0; i < count; i++) {
        AddEntry(&descs[i]);
    }
    return true;
}

void TTextureChange::ReleaseEntries() {
    for (int i = 0; i < m_entryCount; i++) {
        m_entries[i].Release();
    }
}

bool TTextureChange::AddEntry(UnkTextureAnimDesc_8004F22C *desc) {
    UnkTextureAnimEntry_8004F0A4 *entry = &m_entries[m_entryCount];
    entry->material = desc->material;
    RwTexDictionary *dict = RwTexDictionaryGetCurrent();
    if (dict != NULL) {
        RwTexture *baseTex =
            RwTexDictionaryFindNamedTexture(dict, desc->holder->data->originalTextureName);
        if (baseTex != NULL) {
            entry->data = desc->holder->data;
            entry->baseTexture = baseTex;
            entry->textures = static_cast<RwTexture **>(
                AllocateMemory(entry->data->numOfItem * sizeof(RwTexture *), HEAP_ETC));
            for (int i = 0; i < entry->data->numOfItem; i++) {
                char texName[0x40];
                const UnkTextureAnimFrame_8004F0A4 *frames =
                    reinterpret_cast<UnkTextureAnimFrame_8004F0A4 *>(entry->data + 1);
                sprintf(texName, "%s.%d", entry->data->baseName, frames[i].textureIndex);
                entry->textures[i] = RwTexDictionaryFindNamedTexture(dict, texName);
            }
            m_entryCount++;
            return true;
        }
    }
    return false;
}

void TTextureChange::ApplyEntry(int index) {
    UnkTextureAnimEntry_8004F0A4 *entry = &m_entries[index];
    int frame = CalcFrameIndex(entry);
    if (frame >= 0 && frame != entry->currentFrame) {
        RpMaterialSetTexture(entry->material, entry->textures[frame]);
        entry->currentFrame = frame;
    }
}

int TTextureChange::CalcFrameIndex(UnkTextureAnimEntry_8004F0A4 *entry) {
    int i;
    UnkTextureAnimData_8004F0A4 *data = entry->data;
    UnkTextureAnimFrame_8004F0A4 *frames =
        reinterpret_cast<UnkTextureAnimFrame_8004F0A4 *>(data + 1);
    float t;
    if (GetTextureChangeTime() >= 0.0f) {
        t = GetTextureChangeTime();
    } else {
        t = m_time;
    }
    int cycles = static_cast<int>(t / static_cast<float>(data->totalTime));
    t -= static_cast<float>(data->totalTime * cycles);
    for (i = 0; i < data->numOfItem; i++) {
        if (t < static_cast<float>(frames[i].time)) {
            break;
        }
    }
    return i - 1;
}
