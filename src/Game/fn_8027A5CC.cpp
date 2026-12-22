/* Character .one archive resource manager and NPC gadget preload descriptors (no RTTI; file,
 * class, method, and member names are inferred). Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceOneFile.h"
#include "Game/UnkManager_80078C88.h"
#include "Game/UnkResource_80012700.h"
#include <dolphin/types.h>
#include "layout_check.h"

static const int kCharacterEntryCount = 20;

static s32 s_characterToEntry[kCharacterEntryCount] = {
    20, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 0, 12, 15, 16, 17, 18, 19,
};

static const char *s_oneFiles[kCharacterEntryCount] = {
    "character/sonic.one",        "character/tails.one",        "character/knuckles.one",
    "character/amy.one",          "character/rouge.one",        "character/omega.one",
    "character/vector.one",       "character/espio.one",        "character/maria.one",
    "character/bee.one",          "character/eggmonitor.one",   "character/doomseye.one",
    "character/shadow.one",       "character/eshadow.one",      "character/supershadow.one",
    "character/shadow2py.one",    "character/shadow2pmtlp.one", "character/shadow2pmtlb.one",
    "character/shadow2pcnno.one", "character/shadow2pcnng.one",
};

struct UnkManagerEntry_8027AE84 {
    UnkManagerEntry_8027AE84();
    ~UnkManagerEntry_8027AE84();

    void AddRef();
    void Release();
    void Load();
    void Unload();
    /* Inline getter on the encapsulated entry; called through UnkManager_80078C88::m_impl->, this
     * puts boost::scoped_ptr::operator-> at inline depth 2 under GC/2.7 -inline level=1, matching
     * the native out-of-line call at 0x8027AB1C -> 0x8027AB54 (USA). */
    int GetResourceKey() const {
        return m_resourceKey;
    }

    /* 0x0 */ s32 m_id;
    /* 0x4 */ s32 m_resourceKey;
    /* 0x8 */ s32 m_refCount;
    /* 0xC */ bool m_loaded;
};
CHECK_SIZEOF(UnkManagerEntry_8027AE84, 0x10);

struct UnkManagerImpl_8027AC84 {
    UnkManagerImpl_8027AC84();

    /* 0x000 */ UnkManagerEntry_8027AE84 m_entries[kCharacterEntryCount];
};
CHECK_SIZEOF(UnkManagerImpl_8027AC84, 0x140);

UnkManagerEntry_8027AE84::UnkManagerEntry_8027AE84()
    : m_resourceKey(-1), m_refCount(0), m_loaded(false) {}

UnkManagerEntry_8027AE84::~UnkManagerEntry_8027AE84() {}

/* Preconditions: m_id must be in 0..19 when m_resourceKey == -1;
 * UnkResourceManager_800122D4::Instance() must be non-null. On allocation failure, null is passed
 * to UnkResourceManager_800122D4::Register without a null check. */
void UnkManagerEntry_8027AE84::AddRef() {
    if (m_resourceKey == -1) {
        UnkResourceManager_800122D4 *mgr = UnkResourceManager_800122D4::Instance();
        m_resourceKey = mgr->Register(new ResourceOneFile(s_oneFiles[m_id], false));
    }
    ++m_refCount;
}

/* Precondition: UnkResourceManager_800122D4::Instance() must be non-null when m_refCount drops to
 * <= 0. */
void UnkManagerEntry_8027AE84::Release() {
    --m_refCount;
    if (m_refCount <= 0) {
        UnkResourceManager_800122D4::Instance()->Remove(m_resourceKey);
        m_resourceKey = -1;
    }
}

void UnkManagerEntry_8027AE84::Load() {
    if (!m_loaded) {
        AddRef();
        m_loaded = true;
    }
}

void UnkManagerEntry_8027AE84::Unload() {
    if (m_loaded) {
        Release();
        m_loaded = false;
    }
}

UnkManagerImpl_8027AC84::UnkManagerImpl_8027AC84() {
    for (s32 i = 0; i < kCharacterEntryCount; ++i) {
        m_entries[i].m_id = i;
    }
}

UnkManager_80078C88::UnkManager_80078C88() : m_impl(new UnkManagerImpl_8027AC84()) {}

/* Matching workaround: #pragma auto_inline on/reset keeps boost::checked_delete out of line
 * under GC/2.7 -inline noauto (same pattern as SetGenerator::Manager::~Manager). */
#pragma auto_inline on
UnkManager_80078C88::~UnkManager_80078C88() {}
#pragma auto_inline reset

/* Preconditions: m_impl must be non-null and index must be in 0..19. */
int UnkManager_80078C88::GetResourceKey(int index) {
    return m_impl->m_entries[index].GetResourceKey();
}

/* Preconditions: m_impl must be non-null and index must be in 0..19. */
bool UnkManager_80078C88::IsLoaded(int index) {
    UnkResourceManager_800122D4 *mgr = UnkResourceManager_800122D4::Instance();
    int key = GetResourceKey(index);
    switch (mgr->GetLoadState(key)) {
    case 3:
        return true;
    case 4:
        break;
    }
    return false;
}

/* Preconditions: m_impl must be non-null and index must be in 0..19. */
void UnkManager_80078C88::AddRef(int index) {
    m_impl->m_entries[index].AddRef();
}

/* Preconditions: m_impl must be non-null and index must be in 0..19. */
void UnkManager_80078C88::Release(int index) {
    m_impl->m_entries[index].Release();
}

/* Preconditions: m_impl must be non-null and index must be in 0..19. */
void UnkManager_80078C88::Load(int index) {
    m_impl->m_entries[index].Load();
}

/* Preconditions: m_impl must be non-null and index must be in 0..19. */
void UnkManager_80078C88::Unload(int index) {
    m_impl->m_entries[index].Unload();
}

/* Precondition: m_impl must be non-null. */
void UnkManager_80078C88::UnloadAll() {
    for (s32 i = 0; i < kCharacterEntryCount; ++i) {
        m_impl->m_entries[i].Unload();
    }
}

/* Precondition: character must be one of the enumerators. */
int UnkManager_80078C88::fn_8027A994(UnkCharacterId character) {
    return s_characterToEntry[character];
}

static void LoadNpcEntry(int index) {
    UnkManager_80078C88Singleton::Instance()->Load(index);
}

static void UnloadNpcEntry(int index) {
    UnkManager_80078C88Singleton::Instance()->Unload(index);
}

template <int Index> static void LoadNpcHook(void) {
    LoadNpcEntry(Index);
}

template <int Index> static void UnloadNpcHook(void) {
    UnloadNpcEntry(Index);
}

GadgetTypeInfo lbl_8054D978 = {
    "Sonic", LoadNpcHook<0>, UnloadNpcHook<0>, 0, 0, 0x80, 0x191, 4, 0, 0, 0};
GadgetTypeInfo lbl_8054D99C = {
    "Tails", LoadNpcHook<1>, UnloadNpcHook<1>, 0, 0, 0x80, 0x192, 4, 0, 0, 0};
GadgetTypeInfo lbl_8054D9C0 = {
    "Knuckles", LoadNpcHook<2>, UnloadNpcHook<2>, 0, 0, 0x80, 0x193, 4, 0, 0, 0};
GadgetTypeInfo lbl_8054D9E4 = {"Amy", LoadNpcHook<3>, UnloadNpcHook<3>, 0, 0, 0x80, 0x194, 4, 0, 0,
                               0};
GadgetTypeInfo lbl_8054DA08 = {
    "Rouge", LoadNpcHook<4>, UnloadNpcHook<4>, 0, 0, 0x80, 0x195, 4, 0, 0, 0};
GadgetTypeInfo lbl_8054DA2C = {
    "Omega", LoadNpcHook<5>, UnloadNpcHook<5>, 0, 0, 0x80, 0x196, 4, 0, 0, 0};
GadgetTypeInfo lbl_8054DA50 = {
    "Vector", LoadNpcHook<6>, UnloadNpcHook<6>, 0, 0, 0x80, 0x197, 4, 0, 0, 0};
GadgetTypeInfo lbl_8054DA74 = {
    "Espio", LoadNpcHook<7>, UnloadNpcHook<7>, 0, 0, 0x80, 0x198, 4, 0, 0, 0};
GadgetTypeInfo lbl_8054DA98 = {
    "Maria", LoadNpcHook<8>, UnloadNpcHook<8>, 0, 0, 0x80, 0x199, 4, 0, 0, 0};
GadgetTypeInfo lbl_8054DABC = {
    "Charmy", LoadNpcHook<9>, UnloadNpcHook<9>, 0, 0, 0x80, 0x19A, 4, 0, 0, 0};
GadgetTypeInfo lbl_8054DAE0 = {
    "Eggman", LoadNpcHook<10>, UnloadNpcHook<10>, 0, 0, 0x80, 0x19B, 4, 0, 0, 0};
GadgetTypeInfo lbl_8054DB04 = {
    "DoomsEye", LoadNpcHook<11>, UnloadNpcHook<11>, 0, 0, 0x80, 0x19C, 4, 0, 0, 0};
