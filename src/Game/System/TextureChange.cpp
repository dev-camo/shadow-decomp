/* TTextureChange (class name from RTTI at USA (GUPE8P) 0x804ABE28; USA .text
 * 0x8004F0A4..0x8004F930). File name inferred from the class, without its T (see VehicleCar.cpp).
 * Definitions are in reverse address order because the compiler emits them in reverse definition
 * order. */
#include "Game/System/TextureChange.h"
#include "Game/System/TextureChangeManager.h"
#include "Game/System/Memory.h"
#include "Game/Common/TaskManager.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <cstdio>
#include <cstring>

Handle TTextureChange::Create(TextureChangeStock *stocks, int count, const char *name,
                              Task *parent) {
    if (parent) {
        return *(new TTextureChange(parent, stocks, count, name))->GetHandle();
    }
    return *(new TTextureChange(TaskManager::Instance()->GetTaskRoot(TaskRoot::Scene), stocks,
                                count, name))
                ->GetHandle();
}

TTextureChange::TTextureChange(Task *parent, TextureChangeStock *stocks, int count,
                               const char *name)
    : Task(parent) {
    m_taskName = std::string("Texture Change : ") + name + std::string(" : ") +
                 stocks->node->data->originalTextureName;
    m_name = m_taskName.c_str();
    RegisterHandleUser(*this);
    Setup(stocks, count);
}

TTextureChange::~TTextureChange() {
    ReleaseEntries();
    UnregisterHandleUser(*this);
}

void TTextureChange::Update(float dt) {
    m_time += 60.0f * dt;
    for (int i = 0; i < m_entryCount; i++) {
        ApplyEntry(i);
    }
}

bool TTextureChange::Setup(TextureChangeStock *stocks, int count) {
    m_entryCount = 0;
    m_time = 0.0f;
    memset(m_entries, 0, sizeof(m_entries));
    for (int i = 0; i < count; i++) {
        AddEntry(&stocks[i]);
    }
    return true;
}

void TTextureChange::ReleaseEntries() {
    for (int i = 0; i < m_entryCount; i++) {
        m_entries[i].Release();
    }
}

bool TTextureChange::AddEntry(TextureChangeStock *stock) {
    TextureChangeEntry *entry = &m_entries[m_entryCount];
    entry->material = stock->material;
    RwTexDictionary *dict = RwTexDictionaryGetCurrent();
    if (dict) {
        RwTexture *baseTex =
            RwTexDictionaryFindNamedTexture(dict, stock->node->data->originalTextureName);
        if (baseTex) {
            entry->data = stock->node->data;
            entry->baseTexture = baseTex;
            entry->textures = static_cast<RwTexture **>(
                AllocateMemory(entry->data->numOfItem * sizeof(RwTexture *), HEAP_ETC));
            for (int i = 0; i < entry->data->numOfItem; i++) {
                char texName[0x40];
                const TextureChangeItem *items =
                    reinterpret_cast<TextureChangeItem *>(entry->data + 1);
                sprintf(texName, "%s.%d", entry->data->baseName, items[i].textureIndex);
                entry->textures[i] = RwTexDictionaryFindNamedTexture(dict, texName);
            }
            m_entryCount++;
            return true;
        }
    }
    return false;
}

void TTextureChange::ApplyEntry(int index) {
    TextureChangeEntry *entry = &m_entries[index];
    int item = CalcItemIndex(entry);
    if (item < 0) {
        return;
    }

    if (item != entry->currentItem) {
        RpMaterialSetTexture(entry->material, entry->textures[item]);
        entry->currentItem = item;
    }
}

int TTextureChange::CalcItemIndex(TextureChangeEntry *entry) {
    int i;
    TextureChangeData *data = entry->data;
    TextureChangeItem *items = reinterpret_cast<TextureChangeItem *>(data + 1);
    float t;
    if (GetTextureChangeTime() >= 0.0f) {
        t = GetTextureChangeTime();
    } else {
        t = m_time;
    }
    int cycles = static_cast<int>(t / static_cast<float>(data->totalTime));
    t -= static_cast<float>(data->totalTime * cycles);
    for (i = 0; i < data->numOfItem; i++) {
        if (t < static_cast<float>(items[i].time)) {
            break;
        }
    }
    return i - 1;
}
