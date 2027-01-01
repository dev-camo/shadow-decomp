/* Character .one archive resource manager and NPC gadget preload descriptors (no RTTI; class, enum,
 * method and member names are inferred). The file name is inferred from the class and the link
 * order: the North American Xbox release links most files of this folder in alphabetical order, and
 * this one (0x96050) stands between PlayerPostManager.cpp and PlayerShadow.cpp there. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Player/PlayerResourceManager.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Resource/ResourceOneFile.h"
#include <dolphin/types.h>
#include "layout_check.h"

static CharacterResourceManager::Kind s_characterToKind[CharacterResourceManager::KIND_COUNT] = {
    CharacterResourceManager::KIND_COUNT,
    CharacterResourceManager::KIND_SONIC,
    CharacterResourceManager::KIND_TAILS,
    CharacterResourceManager::KIND_KNUCKLES,
    CharacterResourceManager::KIND_AMY,
    CharacterResourceManager::KIND_ROUGE,
    CharacterResourceManager::KIND_OMEGA,
    CharacterResourceManager::KIND_VECTOR,
    CharacterResourceManager::KIND_ESPIO,
    CharacterResourceManager::KIND_MARIA,
    CharacterResourceManager::KIND_CHARMY,
    CharacterResourceManager::KIND_EGG_MONITOR,
    CharacterResourceManager::KIND_DOOMS_EYE,
    CharacterResourceManager::KIND_SONIC,
    CharacterResourceManager::KIND_SHADOW,
    CharacterResourceManager::KIND_2P_YELLOW,
    CharacterResourceManager::KIND_2P_GUN_PINK,
    CharacterResourceManager::KIND_2P_GUN_BLUE,
    CharacterResourceManager::KIND_2P_CANNON_ORANGE,
    CharacterResourceManager::KIND_2P_CANNON_GREEN,
};

static const char *s_oneFiles[CharacterResourceManager::KIND_COUNT] = {
    "character/sonic.one",        "character/tails.one",        "character/knuckles.one",
    "character/amy.one",          "character/rouge.one",        "character/omega.one",
    "character/vector.one",       "character/espio.one",        "character/maria.one",
    "character/bee.one",          "character/eggmonitor.one",   "character/doomseye.one",
    "character/shadow.one",       "character/eshadow.one",      "character/supershadow.one",
    "character/shadow2py.one",    "character/shadow2pmtlp.one", "character/shadow2pmtlb.one",
    "character/shadow2pcnno.one", "character/shadow2pcnng.one",
};

struct CharacterResourceManager::Entry {
    Entry();
    ~Entry();

    void AddRef();
    void Release();
    void Load();
    void Unload();
    /* Inline getter on the encapsulated entry; called through CharacterResourceManager::m_impl->,
     * this puts boost::scoped_ptr::operator-> at inline depth 2 under GC/2.7 -inline level=1,
     * matching the native out-of-line call at 0x8027AB1C -> 0x8027AB54 (USA). */
    int GetResourceKey() const {
        return m_resourceKey;
    }

    /* 0x0 */ Kind m_kind;
    /* 0x4 */ s32 m_resourceKey;
    /* 0x8 */ s32 m_refCount;
    /* 0xC */ bool m_loaded;
};
CHECK_SIZEOF(CharacterResourceManager::Entry, 0x10);

struct CharacterResourceManager::Impl {
    Impl();

    /* 0x000 */ Entry m_entries[KIND_COUNT];
};
CHECK_SIZEOF(CharacterResourceManager::Impl, 0x140);

CharacterResourceManager::Entry::Entry() : m_resourceKey(-1), m_refCount(0), m_loaded(false) {}

CharacterResourceManager::Entry::~Entry() {}

/* Preconditions: m_kind must be in 0..19 when m_resourceKey == -1;
 * ResourceManager::Instance() must be non-null. On allocation failure, null is passed
 * to ResourceManager::Register without a null check. */
void CharacterResourceManager::Entry::AddRef() {
    if (m_resourceKey == -1) {
        ResourceManager *mgr = ResourceManager::Instance();
        m_resourceKey = mgr->Register(new ResourceOneFile(s_oneFiles[m_kind], false));
    }
    ++m_refCount;
}

/* Precondition: ResourceManager::Instance() must be non-null when m_refCount drops to
 * <= 0. */
void CharacterResourceManager::Entry::Release() {
    --m_refCount;
    if (m_refCount <= 0) {
        ResourceManager::Instance()->Remove(m_resourceKey);
        m_resourceKey = -1;
    }
}

void CharacterResourceManager::Entry::Load() {
    if (!m_loaded) {
        AddRef();
        m_loaded = true;
    }
}

void CharacterResourceManager::Entry::Unload() {
    if (m_loaded) {
        Release();
        m_loaded = false;
    }
}

CharacterResourceManager::Impl::Impl() {
    for (s32 i = 0; i < KIND_COUNT; ++i) {
        m_entries[i].m_kind = static_cast<Kind>(i);
    }
}

CharacterResourceManager::CharacterResourceManager() : m_impl(new Impl()) {}

CharacterResourceManager::~CharacterResourceManager() {}

/* Preconditions: m_impl must be non-null and kind must be in 0..19. */
int CharacterResourceManager::GetResourceKey(Kind kind) {
    return m_impl->m_entries[kind].GetResourceKey();
}

/* Preconditions: m_impl must be non-null and kind must be in 0..19. */
bool CharacterResourceManager::IsLoaded(Kind kind) {
    ResourceManager *mgr = ResourceManager::Instance();
    int key = GetResourceKey(kind);
    switch (mgr->GetLoadState(key)) {
    case Resource::LOAD_FINISHED:
        return true;
    case Resource::LOAD_FAILED:
        break;
    }
    return false;
}

/* Preconditions: m_impl must be non-null and kind must be in 0..19. */
void CharacterResourceManager::AddRef(Kind kind) {
    m_impl->m_entries[kind].AddRef();
}

/* Preconditions: m_impl must be non-null and kind must be in 0..19. */
void CharacterResourceManager::Release(Kind kind) {
    m_impl->m_entries[kind].Release();
}

/* Preconditions: m_impl must be non-null and kind must be in 0..19. */
void CharacterResourceManager::Load(Kind kind) {
    m_impl->m_entries[kind].Load();
}

/* Preconditions: m_impl must be non-null and kind must be in 0..19. */
void CharacterResourceManager::Unload(Kind kind) {
    m_impl->m_entries[kind].Unload();
}

/* Precondition: m_impl must be non-null. */
void CharacterResourceManager::UnloadAll() {
    for (s32 i = 0; i < KIND_COUNT; ++i) {
        m_impl->m_entries[i].Unload();
    }
}

/* Precondition: character must be one of the enumerators. */
CharacterResourceManager::Kind CharacterResourceManager::GetKind(CharacterId character) {
    return s_characterToKind[character];
}

static void LoadNpcEntry(CharacterResourceManager::Kind kind) {
    CharacterResourceManagerSingleton::Instance()->Load(kind);
}

static void UnloadNpcEntry(CharacterResourceManager::Kind kind) {
    CharacterResourceManagerSingleton::Instance()->Unload(kind);
}

template <CharacterResourceManager::Kind KindValue> static void LoadNpcHook(void) {
    LoadNpcEntry(KindValue);
}

template <CharacterResourceManager::Kind KindValue> static void UnloadNpcHook(void) {
    UnloadNpcEntry(KindValue);
}

GadgetTypeInfo g_sonicGadgetTypeInfo = {"Sonic",
                                        LoadNpcHook<CharacterResourceManager::KIND_SONIC>,
                                        UnloadNpcHook<CharacterResourceManager::KIND_SONIC>,
                                        0,
                                        0,
                                        0x80,
                                        0x191,
                                        4,
                                        0,
                                        0,
                                        0};
GadgetTypeInfo g_tailsGadgetTypeInfo = {"Tails",
                                        LoadNpcHook<CharacterResourceManager::KIND_TAILS>,
                                        UnloadNpcHook<CharacterResourceManager::KIND_TAILS>,
                                        0,
                                        0,
                                        0x80,
                                        0x192,
                                        4,
                                        0,
                                        0,
                                        0};
GadgetTypeInfo g_knucklesGadgetTypeInfo = {"Knuckles",
                                           LoadNpcHook<CharacterResourceManager::KIND_KNUCKLES>,
                                           UnloadNpcHook<CharacterResourceManager::KIND_KNUCKLES>,
                                           0,
                                           0,
                                           0x80,
                                           0x193,
                                           4,
                                           0,
                                           0,
                                           0};
GadgetTypeInfo g_amyGadgetTypeInfo = {"Amy",
                                      LoadNpcHook<CharacterResourceManager::KIND_AMY>,
                                      UnloadNpcHook<CharacterResourceManager::KIND_AMY>,
                                      0,
                                      0,
                                      0x80,
                                      0x194,
                                      4,
                                      0,
                                      0,
                                      0};
GadgetTypeInfo g_rougeGadgetTypeInfo = {"Rouge",
                                        LoadNpcHook<CharacterResourceManager::KIND_ROUGE>,
                                        UnloadNpcHook<CharacterResourceManager::KIND_ROUGE>,
                                        0,
                                        0,
                                        0x80,
                                        0x195,
                                        4,
                                        0,
                                        0,
                                        0};
GadgetTypeInfo g_omegaGadgetTypeInfo = {"Omega",
                                        LoadNpcHook<CharacterResourceManager::KIND_OMEGA>,
                                        UnloadNpcHook<CharacterResourceManager::KIND_OMEGA>,
                                        0,
                                        0,
                                        0x80,
                                        0x196,
                                        4,
                                        0,
                                        0,
                                        0};
GadgetTypeInfo g_vectorGadgetTypeInfo = {"Vector",
                                         LoadNpcHook<CharacterResourceManager::KIND_VECTOR>,
                                         UnloadNpcHook<CharacterResourceManager::KIND_VECTOR>,
                                         0,
                                         0,
                                         0x80,
                                         0x197,
                                         4,
                                         0,
                                         0,
                                         0};
GadgetTypeInfo g_espioGadgetTypeInfo = {"Espio",
                                        LoadNpcHook<CharacterResourceManager::KIND_ESPIO>,
                                        UnloadNpcHook<CharacterResourceManager::KIND_ESPIO>,
                                        0,
                                        0,
                                        0x80,
                                        0x198,
                                        4,
                                        0,
                                        0,
                                        0};
GadgetTypeInfo g_mariaGadgetTypeInfo = {"Maria",
                                        LoadNpcHook<CharacterResourceManager::KIND_MARIA>,
                                        UnloadNpcHook<CharacterResourceManager::KIND_MARIA>,
                                        0,
                                        0,
                                        0x80,
                                        0x199,
                                        4,
                                        0,
                                        0,
                                        0};
GadgetTypeInfo g_charmyGadgetTypeInfo = {"Charmy",
                                         LoadNpcHook<CharacterResourceManager::KIND_CHARMY>,
                                         UnloadNpcHook<CharacterResourceManager::KIND_CHARMY>,
                                         0,
                                         0,
                                         0x80,
                                         0x19A,
                                         4,
                                         0,
                                         0,
                                         0};
GadgetTypeInfo g_eggmanGadgetTypeInfo = {"Eggman",
                                         LoadNpcHook<CharacterResourceManager::KIND_EGG_MONITOR>,
                                         UnloadNpcHook<CharacterResourceManager::KIND_EGG_MONITOR>,
                                         0,
                                         0,
                                         0x80,
                                         0x19B,
                                         4,
                                         0,
                                         0,
                                         0};
GadgetTypeInfo g_doomsEyeGadgetTypeInfo = {"DoomsEye",
                                           LoadNpcHook<CharacterResourceManager::KIND_DOOMS_EYE>,
                                           UnloadNpcHook<CharacterResourceManager::KIND_DOOMS_EYE>,
                                           0,
                                           0,
                                           0x80,
                                           0x19C,
                                           4,
                                           0,
                                           0,
                                           0};
