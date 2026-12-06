#include "Game/PlayerShadowMotionEye.h"

#include "Game/PlayerBase.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerShadowMotion.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_80038198.h"
#include "Game/fn_80038E84.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80169350.h"
#include "Game/fn_8040_vector_types.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"

namespace Player {
namespace Shadow {

namespace {

/* Moves clump into world when world is non-null and clump is not already in world (behaviour
 * inferred; matches PlayerShadowMotion.cpp's helper). */
inline void SetClumpWorld(RpWorld *world, RpClump *&clump) {
    if (world != 0) {
        RpClump *target = clump;
        RpWorld *current = fn_8046256C(target);
        if (current != world) {
            if (current != 0) {
                fn_804623EC(current, target);
            }
            fn_804622FC(world, target);
        }
    }
}

} // namespace

/* Eyelid blink animation subobject owned by UnkMotionEyeImpl_800B623C (0x2C bytes; placeholder
 * name, 0x800B6550 constructs it). Loads up to 5 eyelid clumps from resources.field_0x30[0..4],
 * clones and registers each in its RenderWare world (initially hidden via fn_80038FC0), and cycles
 * frames 0 -> 4 -> 0 every 0.025 s after a 2.0 s open wait when mode is 0 and not hidden. */
class UnkMotionEyeBlink_800B6550 {
  public:
    UnkMotionEyeBlink_800B6550(const boost::shared_ptr<PlayerBase> &owner,
                               UnkMotionRecord_800AAB74 *headRecord,
                               Unk801A35ACParameters *parameters,
                               const UnkMotionResources_800B0D3C &resources);
    ~UnkMotionEyeBlink_800B6550() {
        for (int i = 0; i < 5; i++) {
            if (m_clumps[i] != 0) {
                RpWorld *world = fn_8046256C(m_clumps[i]);
                if (world != 0) {
                    fn_804623EC(world, m_clumps[i]);
                }
                fn_80457468(m_clumps[i]);
            }
        }
    }

    void Update(float dt);
    void CollectObjects(std::vector<void *> &objects);

    void Hide() {
        if (m_clumps[m_frame] != 0) {
            fn_80038FC0(m_clumps[m_frame]);
        }
        m_hidden = true;
    }

    void Show() {
        if (m_clumps[m_frame] != 0) {
            fn_80038F94(m_clumps[m_frame]);
        }
        m_hidden = false;
    }

    int GetFrame() const {
        return m_frame;
    }

  public:
    /* 0x00 */ UnkMotionRecord_800AAB74 *m_headRecord;
    /* 0x04 */ RpClump *m_clumps[5];
    /* 0x18 */ int m_mode;
    /* 0x1C */ int m_phase;
    /* 0x20 */ float m_timer;
    /* 0x24 */ int m_frame;
    /* 0x28 */ bool m_hidden;
};
CHECK_SIZEOF(UnkMotionEyeBlink_800B6550, 0x2C);

/* Private implementation of Player::Shadow::MotionEye (0x90 bytes; placeholder name, 0x800B623C
 * constructs it). Owns up to 2 eye clumps loaded from resources.field_0x58[0..1] and the eyelid
 * blink subobject m_blink. */
class UnkMotionEyeImpl_800B623C {
  public:
    UnkMotionEyeImpl_800B623C(const boost::shared_ptr<PlayerBase> &owner,
                              const UnkMotionResources_800B0D3C &resources);
    ~UnkMotionEyeImpl_800B623C();

    void Update();
    void CollectObjects(std::vector<void *> &objects);
    void Show();
    void Hide();
    void LoadResources();
    void ReleaseClumps();

    int GetBlinkFrame() const {
        return m_blink->m_frame;
    }

  private:
    /* 0x00 */ UnkMotionEyeBlink_800B6550 *m_blink;
    /* 0x04 */ boost::shared_ptr<PlayerBase> m_owner;
    /* 0x0C */ UnkMotionRecord_800AAB74 *m_headRecord;
    /* 0x10 */ RpClump *m_eyeClumps[2];
    /* 0x18 */ UnkMotionResources_800B0D3C m_resources;
};
CHECK_SIZEOF(UnkMotionEyeImpl_800B623C, 0x90);

UnkMotionEyeBlink_800B6550::UnkMotionEyeBlink_800B6550(const boost::shared_ptr<PlayerBase> &owner,
                                                       UnkMotionRecord_800AAB74 *headRecord,
                                                       Unk801A35ACParameters *parameters,
                                                       const UnkMotionResources_800B0D3C &resources)
    : m_mode(0), m_phase(0), m_timer(0.0f), m_frame(0), m_hidden(false) {
    (void)owner;
    m_headRecord = headRecord;
    UnkResourceManager_800122D4 *manager = fn_800122D4();
    for (int i = 0; i < 5; i++) {
        if (resources.field_0x30[i].field_0x4 >= 0) {
            m_clumps[i] = static_cast<RpClump *>(fn_8001277C(
                manager, resources.field_0x30[i].field_0x0, resources.field_0x30[i].field_0x4));
        } else {
            m_clumps[i] = 0;
        }
    }
    UnkManager_8003A840 *worlds = fn_8003A840();
    for (int i = 0; i < 5; i++) {
        if (m_clumps[i] != 0) {
            m_clumps[i] = fn_80457090(m_clumps[i]);
            int index = fn_80169350(fn_80169364(m_clumps[i]));
            RpWorld *world = fn_800593D0(worlds, index);
            SetClumpWorld(world, m_clumps[i]);
            fn_80038FC0(m_clumps[i]);
            fn_80038198(m_clumps[i], parameters);
        }
    }
}

void UnkMotionEyeBlink_800B6550::Update(float dt) {
    switch (m_mode) {
    case 0: {
        int nextFrame = m_frame;
        if (!m_hidden) {
            m_timer += dt;
            switch (m_phase) {
            case 0:
                if (m_timer >= 2.0f) {
                    m_timer -= 2.0f;
                    m_phase++;
                }
                break;
            case 1:
                if (m_timer >= 0.025f) {
                    m_timer -= 0.025f;
                    nextFrame++;
                    if (nextFrame >= 5) {
                        nextFrame = 4;
                        m_phase++;
                    }
                }
                break;
            case 2:
                if (m_timer >= 0.025f) {
                    m_timer -= 0.025f;
                    nextFrame--;
                    if (nextFrame <= 0) {
                        m_phase = nextFrame = 0;
                    }
                }
                break;
            }
            if (m_frame != nextFrame) {
                if (m_clumps[m_frame] != 0) {
                    fn_80038FC0(m_clumps[m_frame]);
                }
                m_frame = nextFrame;
                if (m_clumps[m_frame] != 0) {
                    fn_80038F94(m_clumps[m_frame]);
                }
            }
        }
        break;
    }
    case 1:
        break;
    }
    if (m_clumps[m_frame] != 0) {
        RwFrame *frame = static_cast<RwFrame *>(m_clumps[m_frame]->object.parent);
        frame->modelling = fn_800591F0(*m_headRecord->field_0x0);
        fn_8048722C(frame);
    }
}

void UnkMotionEyeBlink_800B6550::CollectObjects(std::vector<void *> &objects) {
    void *clump = m_clumps[m_frame];
    if (clump != 0) {
        objects.push_back(clump);
    }
}

UnkMotionEyeImpl_800B623C::UnkMotionEyeImpl_800B623C(const boost::shared_ptr<PlayerBase> &owner,
                                                     const UnkMotionResources_800B0D3C &resources)
    : m_blink(0), m_owner(owner), m_resources(resources) {
    if (m_owner->field_0x230 != 0) {
        PlayerMotion *motion = m_owner->field_0x230;
        m_blink = new UnkMotionEyeBlink_800B6550(m_owner, motion->fn_800AA760(2),
                                                 motion->fn_800AA584(), m_resources);
    }
    m_eyeClumps[0] = 0;
    m_eyeClumps[1] = 0;
    LoadResources();
}

/* Matching workaround: MWCC with -inline noauto,level=1,deferred inlines boost::checked_delete
 * into boost::scoped_ptr<UnkMotionEyeImpl_800B623C>::~scoped_ptr unless auto_inline is enabled on
 * UnkMotionEyeImpl_800B623C's destructor (matching PlayerShadowMotionHand.cpp). Revisit if the
 * project's global MWCC flags change. */
#pragma auto_inline on
UnkMotionEyeImpl_800B623C::~UnkMotionEyeImpl_800B623C() {
    ReleaseClumps();
    delete m_blink;
}
#pragma auto_inline reset

void UnkMotionEyeImpl_800B623C::Update() {
    for (int i = 0; i < 2; i++) {
        if (m_eyeClumps[i] != 0) {
            RwFrame *frame = static_cast<RwFrame *>(m_eyeClumps[i]->object.parent);
            frame->modelling = fn_800591F0(*m_headRecord->field_0x0);
            fn_8048722C(frame);
        }
    }
    m_blink->Update(*m_owner->field_0x60);
}

void UnkMotionEyeImpl_800B623C::CollectObjects(std::vector<void *> &objects) {
    objects.push_back(m_eyeClumps[0]);
    objects.push_back(m_eyeClumps[1]);
    m_blink->CollectObjects(objects);
}

void UnkMotionEyeImpl_800B623C::Show() {
    UnkManager_8003A840 *worlds = fn_8003A840();
    for (int i = 0; i < 2; i++) {
        if (m_eyeClumps[i] != 0) {
            int index = fn_80169350(fn_80169364(m_eyeClumps[i]));
            RpWorld *world = fn_800593D0(worlds, index);
            SetClumpWorld(world, m_eyeClumps[i]);
        }
    }
    m_blink->Show();
}

void UnkMotionEyeImpl_800B623C::Hide() {
    for (int i = 0; i < 2; i++) {
        if (m_eyeClumps[i] != 0) {
            RpWorld *world = fn_8046256C(m_eyeClumps[i]);
            if (world != 0) {
                fn_804623EC(world, m_eyeClumps[i]);
            }
        }
    }
    m_blink->Hide();
}

void UnkMotionEyeImpl_800B623C::LoadResources() {
    int i;
    if (m_owner->field_0x230 != 0) {
        PlayerMotion *motion = m_owner->field_0x230;
        m_headRecord = motion->fn_800AA760(2);
        UnkResourceManager_800122D4 *manager = fn_800122D4();
        for (i = 0; i < 2; i++) {
            if (m_resources.field_0x58[i].field_0x4 >= 0) {
                m_eyeClumps[i] =
                    static_cast<RpClump *>(fn_8001277C(manager, m_resources.field_0x58[i].field_0x0,
                                                       m_resources.field_0x58[i].field_0x4));
            }
        }
        for (i = 0; i < 2; i++) {
            if (m_eyeClumps[i] != 0) {
                m_eyeClumps[i] = fn_80457090(m_eyeClumps[i]);
                fn_80038198(m_eyeClumps[i], motion->fn_800AA584());
            }
        }
    }
    Show();
}

void UnkMotionEyeImpl_800B623C::ReleaseClumps() {
    Hide();
    for (int i = 0; i < 2; i++) {
        if (m_eyeClumps[i] != 0) {
            fn_80457468(m_eyeClumps[i]);
            m_eyeClumps[i] = 0;
        }
    }
}

MotionEye::MotionEye(Task *parent, const boost::shared_ptr<PlayerBase> &owner,
                     const UnkMotionResources_800B0D3C &resources)
    : Task(parent), m_impl(new UnkMotionEyeImpl_800B623C(owner, resources)) {
    m_name = "MotionEye";
}

MotionEye::~MotionEye() {}

void MotionEye::Update(float dt) {
    (void)dt;
    m_impl->Update();
}

void MotionEye::fn_800B5C30() {}

void MotionEye::fn_800B5C0C(std::vector<void *> &objects) {
    m_impl->CollectObjects(objects);
}

void MotionEye::fn_800B5BE8() {
    m_impl->Show();
}

void MotionEye::fn_800B5BC4() {
    m_impl->Hide();
}

int MotionEye::fn_800B5B90() {
    return m_impl->GetBlinkFrame();
}

} // namespace Shadow
} // namespace Player
