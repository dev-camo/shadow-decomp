#ifndef GAME_WEAPONMODEL_H
#define GAME_WEAPONMODEL_H

#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;
struct MaterialParam;

/* One 12-byte record of a part's sub-table (placeholder; the meanings of the words are unknown).
 * fn_80063828 reads the words at 0x0, 0x4 and 0x8 of each record and steps 0xC bytes from one to
 * the next (0x80063890-0x800638F4, USA). A negative word at 0x0 is a sentinel: fn_80063828 then
 * stores 0xFFFF in the record's output entry instead of looking the number up and adding the word
 * at 0x4 (0x80063898-0x800638B0). In the weapon files' descriptions a non-negative word at 0x0 is a
 * number that the weapon's load hook passes to RequestResourceByIndex; some descriptions use -1. */
struct UnkWeaponModelSubPart_80063828 {
    /* 0x0 */ int field_0x0;
    /* 0x4 */ int field_0x4;
    /* 0x8 */ int field_0x8;
};
CHECK_SIZEOF(UnkWeaponModelSubPart_80063828, 0xC);

/* One entry of a weapon model description's table of parts (placeholder; the code behind
 * fn_8006465C reads it, and the meanings of the words are unknown). In the weapon files'
 * descriptions, field_0x8, field_0xC (unless it is -1) and the first word of each of the field_0x14
 * records that field_0x10 points to (unless it is negative, see UnkWeaponModelSubPart_80063828) are
 * numbers that the weapon's load hook passes to RequestResourceByIndex. */
struct UnkWeaponModelPart_8006465C {
    /* 0x00 */ int field_0x0;
    /* 0x04 */ int field_0x4;
    /* 0x08 */ int field_0x8;
    /* 0x0C */ int field_0xC;
    /* 0x10 */ const UnkWeaponModelSubPart_80063828 *field_0x10;
    /* 0x14 */ int field_0x14; /* the number of records at field_0x10 */
};
CHECK_SIZEOF(UnkWeaponModelPart_8006465C, 0x18);

/* The description a weapon model is built from (placeholder): a table of parts and the ids of the
 * frames of the first part that the model looks up, each with its count. The North American Xbox
 * release prints an id that is not there as NodeID (0x26A540). */
struct UnkWeaponModelDesc_8006465C {
    /* 0x00 */ const UnkWeaponModelPart_8006465C *parts; /* name inferred */
    /* 0x04 */ int partCount;                            /* name inferred */
    /* 0x08 */ const int *nodeIds;
    /* 0x0C */ int nodeCount; /* name inferred */
};
CHECK_SIZEOF(UnkWeaponModelDesc_8006465C, 0x10);

/* The 0x24-byte object that a weapon model owns (placeholder; built by fn_8006465C). */
class UnkModel_8006465C;

/* The model object of a weapon, as at 0x1C of Weapon::WeaponBase and 0x4 of Weapon::Item. The North
 * American Xbox release names the class in a message of the function that looks up its frames
 * (0x26A540). It owns the object that fn_8006465C builds from a description; the functions at
 * 0x80063130-0x8006330C forward to that object. */
class WeaponModel {
  public:
    /* Builds the object from desc for owner (0x80063428): allocates it and stores it at 0x0
     * (0x80063444-0x80063468). The const qualifiers and the reference and pointer spellings of
     * owner and desc are inferred. */
    WeaponModel(const boost::weak_ptr<CharInfo> &owner, const UnkWeaponModelDesc_8006465C *desc);
    /* As above, with the models of the resource file resourceKey (USA 0x800633C8). */
    WeaponModel(const boost::weak_ptr<CharInfo> &owner, int resourceKey,
                const UnkWeaponModelDesc_8006465C *desc);
    /* As above for an empty owner (USA 0x80063484). */
    WeaponModel(int resourceKey, const UnkWeaponModelDesc_8006465C *desc);
    /* Destroys the object at 0x0 (0x8006330C, through 0x80063358 and 0x800633A4). */
    ~WeaponModel();

    /* The functions below pass their arguments on to the object's function named in each comment
     * (behaviour from their bodies; purposes inferred where stated). */

    /* fn_80063F94, with parameters, which it passes to SetClumpMaterialParam for each part's clump;
     * the callback that reaches (SetAtomicMaterialParam) tests parameters for null before it reads
     * the float at 0x28. Vehicle::AirSaucer::SetMaterialParam passes its own parameter on, and
     * EnemyWeapon's kind setter passes the parameters it holds (USA (GUPE8P) 0x801AB7C4). */
    void SetMaterialParam(const MaterialParam *parameters);
    /* fn_80063FFC; Weapon::WeaponBase's fn_8005CF64 calls it. */
    void fn_80063130();
    /* fn_8006407C; Weapon::WeaponBase's fn_8005CF38 calls it. */
    void fn_80063154();
    /* Returns whether bit 1 of the owned object's flag word is set (USA (GUPE8P) 0x80063178,
     * through the getter at 0x800631A4). */
    bool fn_80063178();
    /* fn_800640FC; Vehicle::AirSaucer calls it when its damage timer runs out, after fn_800631D0 at
     * each update of the timer. */
    void fn_800631AC();
    /* Sets bit 1 of the owned object's flag word (USA (GUPE8P) 0x800631D0;
     * Weapon::Item::fn_8005F09C calls it). */
    void fn_800631D0();
    /* Stores *scale into m_parts[modelIndex].m_scale of the owned object (USA (GUPE8P) 0x800631FC;
     * scale and modelIndex are unchecked). The North American Xbox release prints "the model index
     * is odd", in Japanese, when the index is not below the number of parts (0x26A1D0). */
    void fn_800631FC(int modelIndex, const Vector3 *scale);
    /* fn_8006414C: returns the matrix of the model's frame index. The North American Xbox release's
     * function names itself in its check of the index (0x26A190). The frames are 0x34-byte records
     * with the matrix at 0x4, in the array at 0xC of the owned object. fn_8006414C compares the
     * signed index with the count at 0x4 (0x8006414C-0x80064154) and returns frame 0's matrix when
     * the index is at or above the count (0x8006416C-0x80064174); a negative index is not rejected.
     * The result points into that array, which is destroyed with the model
     * (0x8006461C-0x80064624). */
    Matrix34 *GetFrameMatrix(int index);
    /* fn_80064178, with arg1 (Weapon::EggBazooka and Weapon::EggGun pass 1 before playing shot
     * effects). */
    void fn_80063258(int arg1);
    /* fn_800642B4: sets ST_MTN_FLG_LOOP in the play work of each of the object's parts that has one
     * (Player::Npc::Tails::Tail calls it after fn_80063258). */
    void fn_8006327C();
    /* fn_80064320: advances the model by dt (inferred). */
    void fn_800632A0(float dt);
    /* fn_80064410: places the model at matrix: it converts matrix with ToRwMatrix into the
     * modelling matrix of the frame at 0x18 of the owned object, updates that frame
     * (RwFrameUpdateObjects) and calls fn_80063DAC. The const qualifier of matrix is inferred
     * (fn_80064410 only reads it). */
    void fn_800632C4(const Matrix34 *matrix);
    /* fn_800644DC: places the model (Weapon::Item passes a position and a rotation). */
    void fn_800632E8(const Vector3 *position, const UnkRotation3 *rotation);

    /* 0x00 */ boost::scoped_ptr<UnkModel_8006465C> field_0x0;

  private:
    /* Copying has not been recovered; a shallow copy would destroy the object at 0x0 twice
     * (declared only, as in C++03). */
    WeaponModel(const WeaponModel &);
    WeaponModel &operator=(const WeaponModel &);
};
CHECK_SIZEOF(WeaponModel, 0x4);

#endif
