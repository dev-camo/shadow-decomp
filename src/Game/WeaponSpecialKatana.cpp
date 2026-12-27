/* Katana (class name from RTTI, with Weapon::WeaponStickBase as its only direct base): the weapon
 * stick of the two weapon kinds "Katana01" and "Katana02". It strikes along the line between the
 * positions of its model's frames 0 and 1 and can keep a Test::EffLocusMultiVtx task (the trail;
 * name inferred) on that line. StartAttack also passes bullet parameters to fn_80051C34 with the
 * weapon kind as the bullet kind unless the stick is already attacking. The file name and the
 * class's unnamed namespace come from the RTTI name "@unnamed@WeaponSpecialKatana_cpp@::Katana".
 * Member names and the names of the static and non-virtual methods are inferred from the code.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/AngleConversion.h"
#include "Game/CharInfo.h"
#include "Game/ColorARGB.h"
#include "Game/EffLocusMultiVtx.h"
#include "Game/MetersToUnits.h"
#include "Game/Task.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/AudioManager.h"
#include "Game/WeaponModel.h"
#include "Game/WeaponItem.h"
#include "Game/WeaponStickBase.h"
#include "Game/ResourceRequest.h"
#include "Game/WeaponSpecialInitialize.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace {

/* The two weapon kinds of the katana, passed to WeaponStickBase and fn_8005B760. RequestBullet
 * passes the weapon's kind to fn_80051C34 as the bullet kind, so the kinds that the two
 * hooks below pass to fn_80051CC8 and fn_80051C80 are written with the same constants
 * (inferred). */
const int kKatana01Kind = 0x39;
const int kKatana02Kind = 0x3A;

/* The model descriptions of the weapon and of its item, shared by both weapon kinds (placeholder
 * names, see WeaponModel.h). */
const UnkWeaponModelPart_8006465C s_weaponParts[2] = {
    {-1, 0x2328, 0x4B, -1, 0, 0},
    {0x233C, -1, 0x4C, -1, 0, 0},
};

const int s_weaponNumbers[2] = {0x233C, 0x233D};

const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 2, s_weaponNumbers, 2};

const UnkWeaponModelPart_8006465C s_itemParts[2] = {
    {-1, 0x801, 0x4B, -1, 0, 0},
    {0x233C, -1, 0x4C, -1, 0, 0},
};

const int s_itemNumbers[2] = {0x2328, 0x801};

const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 2, s_itemNumbers, 2};

/* The names of the two weapon kind descriptions. */
const char *s_katana01Name = "Katana01";
const char *s_katana02Name = "Katana02";

/* The colour that StartAttack passes to the trail. */
ColorARGB s_trailColor(0xA5, 0, 0xFF);

class Katana : public Weapon::WeaponStickBase {
  public:
    /* kind and damage are passed on to WeaponStickBase. The original has no out-of-line
     * constructor; the two Create functions expand it. */
    Katana(const boost::weak_ptr<CharInfo> &owner, int kind, float damage)
        : Weapon::WeaponStickBase(owner, kind, damage) {
        field_0x3C = false;
        field_0x1C = new WeaponModel(owner, &s_weaponModel);
        m_trail = 0;
    }
    virtual ~Katana();
    /* Also passes position and rotation to fn_800632E8 of the model. */
    virtual void fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation);
    /* Also passes dt to fn_800632A0 of the model and calls UpdateLine. */
    virtual void Update(float dt);
    /* Pass the model to fn_80063130 or fn_80063154 when it exists, as the base implementations do,
     * call the trail's Show or Hide when there is a trail, and clear or set field_0x3C. */
    virtual void fn_8005CF64();
    virtual void fn_8005CF38();
    /* StartAttack first creates the trail when there is none and field_0x3C is clear, then calls
     * RequestBullet unless the stick is already attacking; EndAttack releases the trail first. */
    virtual void StartAttack();
    virtual void EndAttack();
    /* Plays sound 0xE024 + index (as a 16-bit id) at the weapon's position. */
    virtual void PlaySound(int index);

    /* The functions of the two weapon kind descriptions. */
    static Weapon::WeaponBase *CreateKatana01(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateKatana01Item();
    static Weapon::WeaponBase *CreateKatana02(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateKatana02Item();

    /* Sets the stick's line to the positions of the model's frames 0 and 1. When there is a trail,
     * copies them to m_points while fn_8004EAC0 returns true for the trail task, and otherwise
     * forgets the trail. */
    void UpdateLine();
    /* Passes bullet parameters to fn_80051C34 with m_kind as the bullet kind. fn_80069540 builds
     * them from a matrix at the owner's position, rotated by the owner's rotation in the owner's
     * rotate order and then turned half a turn by Matrix34::RotateY. The locked owner is not tested
     * for null. */
    void RequestBullet();

    /* Calls the trail's DetachPoints, which stops it reading m_points, and forgets it, if there is
     * one. The destructor makes the same store of null after the call as EndAttack, although
     * nothing reads m_trail after it there; that both expand one inline is inferred from that. */
    void ReleaseTrail() {
        if (m_trail != 0) {
            m_trail->DetachPoints();
            m_trail = 0;
        }
    }

    /* 0x3C */ bool field_0x3C;     /* set by fn_8005CF38, cleared by fn_8005CF64 */
    /* 0x40 */ Vector3 m_points[2]; /* the trail's points (its constructor gets them) */
    /* 0x58 */ Test::EffLocusMultiVtx *m_trail;
};
CHECK_SIZEOF(Katana, 0x5C);

Katana::~Katana() {
    delete field_0x1C;
    ReleaseTrail();
}

void Katana::fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation) {
    Weapon::WeaponStickBase::fn_8005CFF0(position, rotation);
    field_0x1C->fn_800632E8(position, rotation);
}

void Katana::Update(float dt) {
    Weapon::WeaponStickBase::Update(dt);
    field_0x1C->fn_800632A0(dt);
    UpdateLine();
}

void Katana::fn_8005CF64() {
    if (field_0x1C != 0) {
        field_0x1C->fn_80063130();
    }
    if (m_trail != 0) {
        m_trail->Show();
    }
    field_0x3C = false;
}

void Katana::fn_8005CF38() {
    if (field_0x1C != 0) {
        field_0x1C->fn_80063154();
    }
    if (m_trail != 0) {
        m_trail->Hide();
    }
    field_0x3C = true;
}

void Katana::StartAttack() {
    if (m_trail == 0 && !field_0x3C) {
        m_trail = new Test::EffLocusMultiVtx(10, 2, m_points, 0, s_trailColor);
        UpdateLine();
    }
    if (!IsAttacking()) {
        RequestBullet();
    }
    Weapon::WeaponStickBase::StartAttack();
}

void Katana::EndAttack() {
    ReleaseTrail();
    Weapon::WeaponStickBase::EndAttack();
}

void Katana::PlaySound(int index) {
    AudioManager::Instance()->Play(index + 0xE024, &m_position, 0, SE_OPTION_POSITION);
}

void Katana::RequestBullet() {
    boost::shared_ptr<CharInfo> owner(m_owner.lock());

    Matrix34 matrix(Matrix34::Translation(owner->m_position));

    matrix = GetRotatedMatrix(matrix, &owner->m_rotation, fn_801DBD00(owner->m_rotateOrder));
    matrix.RotateY(DegreesToRadians(180.0f));

    fn_80051C34(m_kind, fn_80069540(this, &matrix));
}

void Katana::UpdateLine() {
    Vector3 start = GetTranslation(field_0x1C->GetFrameMatrix(0));
    Vector3 end = GetTranslation(field_0x1C->GetFrameMatrix(1));

    SetLine(start, end);

    if (m_trail != 0) {
        if (!fn_8004EAC0(m_trail)) {
            m_trail = 0;
        } else {
            m_points[0] = start;
            m_points[1] = end;
        }
    }
}

} // namespace

namespace WeaponSpecialKatana {

/* Passes the two numbers of the model descriptions' parts (field_0x8 of each part) to
 * RequestResourceByIndex, and each weapon kind to fn_80051CC8 as a bullet kind and to fn_8005B760.
 * Apart from the name it prints first, Weapon::HeavyShot::Initialize makes the same calls for its
 * numbers and kinds; that this is the katana's load hook is inferred from that.
 * WeaponSpecial::Initialize calls it first, before five other functions. */
void Initialize() {
    RequestResourceByIndex(0x4B, REQUEST_FILE);
    RequestResourceByIndex(0x4C, REQUEST_FILE);
    fn_80051CC8(kKatana01Kind);
    fn_80051CC8(kKatana02Kind);
    fn_8005B760(kKatana01Kind);
    fn_8005B760(kKatana02Kind);
}

/* Passes each bullet kind to fn_80051C80, as Weapon::HeavyShot::Finalize does for its kind; that
 * this is the unload hook is inferred from that. WeaponSpecial::Finalize calls it first, before
 * five other functions. */
void Finalize() {
    fn_80051C80(kKatana01Kind);
    fn_80051C80(kKatana02Kind);
}

} // namespace WeaponSpecialKatana

namespace {

/* Each description has its own pair of functions in the original. The two Create functions differ
 * in the kind and the float that they pass to the constructor; the two item functions have the same
 * body. */
Weapon::WeaponBase *Katana::CreateKatana01(const boost::weak_ptr<CharInfo> &owner) {
    return new Katana(owner, kKatana01Kind, 4.0f);
}

Weapon::Item *Katana::CreateKatana01Item() {
    return new Weapon::Item(&s_itemModel);
}

Weapon::WeaponBase *Katana::CreateKatana02(const boost::weak_ptr<CharInfo> &owner) {
    return new Katana(owner, kKatana02Kind, 8.0f);
}

Weapon::Item *Katana::CreateKatana02Item() {
    return new Weapon::Item(&s_itemModel);
}

} // namespace

/* The weapon kind descriptions of the two katanas (layout in WeaponItem.h). */
UnkWeaponDescription_8005B9D4 g_katana01Description = {
    s_katana01Name,
    Katana::CreateKatana01,
    Katana::CreateKatana01Item,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    4,
    3,
    0x2001,
    0.0f,
    0.0f,
    0.0f,
};

UnkWeaponDescription_8005B9D4 g_katana02Description = {
    s_katana02Name,
    Katana::CreateKatana02,
    Katana::CreateKatana02Item,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    8,
    3,
    0x2001,
    0.0f,
    0.0f,
    0.0f,
};
