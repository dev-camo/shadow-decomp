/* Katana (class name from RTTI, with Weapon::WeaponStickBase as its only direct base): the weapon
 * stick of the two weapon kinds Katana01 and Katana02. It strikes along the line between the
 * positions of its model's frames 0 and 1 and can keep a Test::EffLocusMultiVtx task (the trail;
 * name inferred) on that line. StartAttack also shoots a bullet of the weapon kind unless the stick
 * is already attacking. The file name and the class's unnamed namespace come from the RTTI name
 * "@unnamed@WeaponSpecialKatana_cpp@::Katana". Member names and the names of the static and
 * non-virtual methods are inferred from the code. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharInfo.h"
#include "Game/Math/ColorARGB.h"
#include "Game/Effect/EffLocusMultiVtx.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/System/Task.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Weapon/WeaponFile.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Weapon/WeaponItem.h"
#include "Game/Weapon/WeaponStickBase.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Weapon/WeaponSpecial.h"
#include "Game/Weapon/WeaponUtility.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace {

/* The colour that StartAttack passes to the trail. */
const ColorARGB s_trailColor(0xA5, 0, 0xFF);

/* The model descriptions of the weapon and of its item, shared by both weapon kinds. */
const WeaponModelPartDesc s_weaponParts[2] = {
    {-1, 0x2328, WeaponFile::SPCLKATANA_DFF, -1, 0, 0},
    {0x233C, -1, WeaponFile::SPCLKATANA_EFF_DFF, -1, 0, 0},
};

const int s_weaponNodeIds[2] = {0x233C, 0x233D};

const WeaponModelDesc s_weaponModel = {s_weaponParts, 2, s_weaponNodeIds, 2};

const WeaponModelPartDesc s_itemParts[2] = {
    {-1, 0x801, WeaponFile::SPCLKATANA_DFF, -1, 0, 0},
    {0x233C, -1, WeaponFile::SPCLKATANA_EFF_DFF, -1, 0, 0},
};

const int s_itemNodeIds[2] = {0x2328, 0x801};

const WeaponModelDesc s_itemModel = {s_itemParts, 2, s_itemNodeIds, 2};

class Katana : public Weapon::WeaponStickBase {
  public:
    /* kind and damage are passed on to WeaponStickBase. Only the two Create functions call the
     * constructor. The GameCube expands it there, and its linker removes the copy. The PS2 release
     * (SLUS-21261) and the North American Xbox release call it (0x541260 and 0x26BF20). */
    Katana(const boost::weak_ptr<CharInfo> &owner, Weapon::Kind::Id kind, float damage,
           const WeaponModelDesc *modelDesc);
    virtual ~Katana();
    /* Also places the model. */
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* Also advances the model and calls UpdateLine. */
    virtual void Update(float dt);
    /* Show or hide the model and the trail, when they exist. */
    virtual void Show();
    virtual void Hide();
    /* StartAttack also creates the trail, unless the katana is hidden or has one already, and calls
     * RequestBullet unless an attack is running; EndAttack releases the trail. */
    virtual void StartAttack();
    virtual void EndAttack();
    /* Plays sound SE_SY36_KATANA1 + index (as a 16-bit id) at the weapon's position. */
    virtual void PlaySound(int index);

    /* The functions of the two weapon kind descriptions. */
    static Weapon::WeaponBase *CreateKatana01(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateKatana01Item();
    static Weapon::WeaponBase *CreateKatana02(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateKatana02Item();

    /* Sets the stick's line to the positions of the model's frames 0 and 1, which are the trail's
     * points too. A trail that has finished is forgotten. */
    void UpdateLine();
    /* Shoots a bullet of m_kind (Weapon::Bullet::Create). MakeBulletParam builds its parameters
     * from a matrix at the owner's position, rotated by the owner's rotation in the owner's rotate
     * order and then turned half a turn by Matrix34::RotateY. The locked owner is not tested for
     * null. */
    void RequestBullet();

    /* Calls the trail's DetachPoints, which stops it reading m_points, and forgets it, if there is
     * one. The destructor makes the same store of null after the call as EndAttack, although
     * nothing reads m_trail after it there; that both expand one inline is inferred from that. */
    void ReleaseTrail() {
        if (m_trail) {
            m_trail->DetachPoints();
            m_trail = 0;
        }
    }

    /* 0x3C */ bool m_hidden;
    /* 0x40 */ Vector3 m_points[2]; /* the trail's points (its constructor gets them) */
    /* 0x58 */ Test::EffLocusMultiVtx *m_trail;
};
CHECK_SIZEOF_GC(Katana, 0x5C);

Katana::Katana(const boost::weak_ptr<CharInfo> &owner, Weapon::Kind::Id kind, float damage,
               const WeaponModelDesc *modelDesc)
    : Weapon::WeaponStickBase(owner, kind, damage) {
    m_hidden = false;
    m_model = new WeaponModel(owner, modelDesc);
    m_trail = 0;
}

Katana::~Katana() {
    delete m_model;
    ReleaseTrail();
}

void Katana::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    Weapon::WeaponStickBase::SetTransform(position, rotation);
    m_model->SetTransform(position, rotation);
}

void Katana::Update(float dt) {
    Weapon::WeaponStickBase::Update(dt);
    m_model->Update(dt);
    UpdateLine();
}

void Katana::Show() {
    if (m_model) {
        m_model->Show();
    }
    if (m_trail) {
        m_trail->Show();
    }
    m_hidden = false;
}

void Katana::Hide() {
    if (m_model) {
        m_model->Hide();
    }
    if (m_trail) {
        m_trail->Hide();
    }
    m_hidden = true;
}

void Katana::StartAttack() {
    if (!m_trail && !m_hidden) {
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
    AudioManager::Instance()->Play(index + SE_SY36_KATANA1, &m_position, 0, SE_OPTION_POSITION);
}

void Katana::RequestBullet() {
    boost::shared_ptr<CharInfo> owner(m_owner.lock());

    Matrix34 matrix(Matrix34::Translation(owner->m_position));

    matrix = GetRotatedMatrix(matrix, &owner->m_rotation, fn_801DBD00(owner->m_rotateOrder));
    matrix.RotateY(DegreesToRadians(180.0f));

    Weapon::Bullet::Create(m_kind, Weapon::MakeBulletParam(this, &matrix));
}

void Katana::UpdateLine() {
    Vector3 start = GetTranslation(m_model->GetFrameMatrix(0));
    Vector3 end = GetTranslation(m_model->GetFrameMatrix(1));

    SetLine(start, end);

    if (m_trail) {
        if (!m_trail->IsAlive()) {
            m_trail = 0;
        } else {
            m_points[0] = start;
            m_points[1] = end;
        }
    }
}

} // namespace

namespace WeaponSpecialKatana {

/* Requests the two files that the model descriptions name, initializes the bullets of both kinds
 * and makes the kinds available. That this is the katanas' load hook is inferred from
 * Weapon::HeavyShot::Initialize, which also makes these calls. WeaponSpecial::Initialize calls
 * it. */
void Initialize() {
    RequestResourceByIndex(WeaponFile::SPCLKATANA_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::SPCLKATANA_EFF_DFF, REQUEST_FILE);
    Weapon::Bullet::Initialize(Weapon::Kind::Katana01);
    Weapon::Bullet::Initialize(Weapon::Kind::Katana02);
    Weapon::SetAvailable(Weapon::Kind::Katana01);
    Weapon::SetAvailable(Weapon::Kind::Katana02);
}

/* Finalizes the bullets of both kinds. That this is the unload hook is inferred from
 * Weapon::HeavyShot::Finalize, which also does that. WeaponSpecial::Finalize calls it. */
void Finalize() {
    Weapon::Bullet::Finalize(Weapon::Kind::Katana01);
    Weapon::Bullet::Finalize(Weapon::Kind::Katana02);
}

} // namespace WeaponSpecialKatana

namespace {

const char *s_katana01Name = "Katana01";

/* Each description has its own pair of functions in the original. The two Create functions differ
 * in the kind and the float that they pass to the constructor; the two item functions have the same
 * body. */
Weapon::WeaponBase *Katana::CreateKatana01(const boost::weak_ptr<CharInfo> &owner) {
    return new Katana(owner, Weapon::Kind::Katana01, 4.0f, &s_weaponModel);
}

Weapon::Item *Katana::CreateKatana01Item() {
    return new Weapon::Item(&s_itemModel);
}

} // namespace

Weapon::Description g_katana01Description = {
    s_katana01Name,
    Katana::CreateKatana01,
    Katana::CreateKatana01Item,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    4,
    3,
    SE_WV01_GETWEAPON2,
    0.0f,
    0.0f,
    0.0f,
};

namespace {

const char *s_katana02Name = "Katana02";

Weapon::WeaponBase *Katana::CreateKatana02(const boost::weak_ptr<CharInfo> &owner) {
    return new Katana(owner, Weapon::Kind::Katana02, 8.0f, &s_weaponModel);
}

Weapon::Item *Katana::CreateKatana02Item() {
    return new Weapon::Item(&s_itemModel);
}

} // namespace

Weapon::Description g_katana02Description = {
    s_katana02Name,
    Katana::CreateKatana02,
    Katana::CreateKatana02Item,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    8,
    3,
    SE_WV01_GETWEAPON2,
    0.0f,
    0.0f,
    0.0f,
};
