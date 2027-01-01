#ifndef GAME_SAVECYCLE_TMEMORYCARDCTRL_H
#define GAME_SAVECYCLE_TMEMORYCARDCTRL_H

#include "Game/System/Task.h"
#include "layout_check.h"
#include <dolphin/types.h>

class TMemoryCardDrive;
class TMemoryCardHeader;
struct SAVEDATA;

/* TMemoryCardCtrl (class name from the RTTI name of its vtable, USA (GUPE8P) 0x805528D8): the
 * memory-card task that SaveCycle::CardTaskOwner owns. It runs one save-file operation at a time on
 * the card in slot A and stores its result for the save-cycle phases. The method names Initialize,
 * Finalize, Create, CreateHeaderTitle, DriveErr, CheckEnough, GetResult, GetStatus, SetMode,
 * ExecDelete, ExecWrite, ExecReadCheckID, ExecRead, ExecFormat, ExecExistNum, ExecExist,
 * ExecCreate, Get_Exist, Req_Delete, Req_Format, Req_Exist, Req_Create, Req_Write and Req_Read, as
 * well as the nested enum names eMC_MODE and eMC_SUBMODE, come from an unstripped PS2 binary of
 * Sonic Heroes, where they appear in the same definition order and access the same offsets.
 * SetCheckID, ExecCheckID, enumerator names and member names are inferred from the bodies. */
class TMemoryCardCtrl : public Task {
  public:
    enum eMC_MODE {
        MC_MODE_NONE = 0,
        MC_MODE_CREATE = 1,
        MC_MODE_READ = 2,
        /* Nothing in this game starts MC_MODE_READ_CHECK_ID (Sonic Heroes has Req_ReadCheckID). */
        MC_MODE_READ_CHECK_ID = 3,
        MC_MODE_WRITE = 4,
        MC_MODE_EXIST = 5,
        MC_MODE_EXIST_NUM = 6,
        MC_MODE_FORMAT = 7,
        MC_MODE_DELETE = 8,
        /* Nothing in the GameCube releases starts MC_MODE_CHECK_ID (the PS2 release SLUS-21261
         * still has the request function for mode 9 at 0x577FA0 and calls it at 0x6643B0). */
        MC_MODE_CHECK_ID = 9
    };

    enum eMC_SUBMODE { MC_SUBMODE_0 = 0, MC_SUBMODE_1 = 1, MC_SUBMODE_2 = 2 };

    /* Per-slot status stored in m_slotStates (inferred enum and enumerator names; the PS2 release
     * SLUS-21261 stores each of the 100 states as a single byte at 0x577684 in SetMode while the
     * GameCube stores words, matching how enumerations differ between the two builds; Sonic
     * Heroes' Is_Exist(int) const returns this state). */
    enum SlotState { SLOT_NONE = 0, SLOT_VALID = 1, SLOT_UNKNOWN = 2, SLOT_BROKEN = 3 };

    /* Operation results returned by GetResult() and DriveErr() (inferred enum and enumerator
     * names). Matches TMemoryCardDrive::Result, with RESULT_ID_MISMATCH added for the check of the
     * save's ID in ExecWrite and ExecCheckID. */
    enum Result {
        RESULT_OK = 0,
        RESULT_BUSY = 1,
        RESULT_ERROR = 2,
        RESULT_NO_CARD = 3,
        RESULT_WRONG_DEVICE = 4,
        RESULT_BROKEN = 5,
        RESULT_UNFORMATTED = 6,
        RESULT_NO_SPACE = 7,
        RESULT_CORRUPT = 8,
        RESULT_NO_FILE = 9,
        RESULT_EXIST = 10,
        RESULT_ID_MISMATCH = 11,
        RESULT_WRONG_ENCODING = 12
    };

    /* Phases of ExecWrite stored in m_writePhase (names inferred from ExecWrite; m_writePhase is a
     * 4-byte word in the PS2 release SLUS-21261 at 0x577610, 0x577848, 0x5778F4 and 0x577A54). */
    enum WritePhase { WRITE_PHASE_CHECK_READ = 0, WRITE_PHASE_WRITE = 1 };

    /* Loads the banner and icon textures and caches SaveData::Instance(). */
    static void Initialize();
    /* Frees the banner and icon textures and clears g_IsWrite and the cached save pointer. */
    static void Finalize();
    /* Allocates a TMemoryCardCtrl task under parent. */
    static Task *Create(Task *parent);

    TMemoryCardCtrl(Task *parent);
    virtual ~TMemoryCardCtrl();
    /* Advances m_drive, resets the slot states while DriveErr() is nonzero, and runs one step of
     * the current operation. */
    virtual void Update(float dt);

    /* Creates the header object with the banner, the first icon and the two texts.
     * Matching workaround: an inferred inline member of the source file (name inferred).
     * CreateHeaderTitle stays a call there (USA (GUPE8P) 0x802992A8 and 0x802998B8), as the
     * compiler leaves a function of this size only if it contains a call that could be expanded as
     * well. Revisit when a release with a copy turns up. */
    void CreateHeader(const char *title, const char *comment);
    /* Replaces the header object with one for the current area's title and comment. */
    void CreateHeaderTitle();
    /* Returns m_drive->GetDriveErr(). */
    int DriveErr() const;
    /* Stores flag in m_checkID. The save phase clears it in STATE_FORCE_WRITE before falling
     * through to STATE_REQ_WRITE and sets it in STATE_WAIT_WRITE once the task has finished. While
     * it is set, ExecWrite and ExecCheckID also require the file to have the ID of the save in
     * memory. */
    void SetCheckID(bool flag);
    /* Returns m_drive->DriveInfo_CheckFree(m_fileSize). */
    bool CheckEnough() const;
    /* Returns m_result. */
    int GetResult() const;
    /* Returns whether m_mode is nonzero. */
    int GetStatus() const;
    /* Returns m_existCount while m_mode is MC_MODE_NONE, otherwise 0. */
    int Get_Exist() const;
    /* Each starts an operation while m_mode is MC_MODE_NONE and m_drive->GetStatus() is 0, calling
     * SetMode(mode, 0) and returning true; otherwise it returns false. */
    bool Req_Delete();
    bool Req_Format();
    bool Req_Exist();
    bool Req_Create();
    bool Req_Write();
    bool Req_Read();

    /* Stores the state of a save slot. Matching workaround: an inferred inline member (name
     * inferred), like CreateHeader: SetMode, which uses it, stays a call at all 23 places of its
     * own file (USA (GUPE8P) 0x80299074, for example). Revisit when a release with a copy turns
     * up. */
    void SetSlotState(int slot, SlotState state) {
        m_slotStates[slot] = state;
    }

    /* Starts mode (MC_MODE_NONE ends the current one) with the slot index that ExecExistNum
     * reads. */
    void SetMode(eMC_MODE mode, int slot);
    /* One step of each operation; subMode is m_subMode. */
    void ExecCheckID(eMC_SUBMODE subMode);
    void ExecDelete(eMC_SUBMODE subMode);
    void ExecWrite(eMC_SUBMODE subMode);
    void ExecReadCheckID(eMC_SUBMODE subMode);
    void ExecRead(eMC_SUBMODE subMode);
    void ExecFormat(eMC_SUBMODE subMode);
    void ExecExistNum(eMC_SUBMODE subMode);
    void ExecExist(eMC_SUBMODE subMode);
    void ExecCreate(eMC_SUBMODE subMode);

    /* 0x28 */ TMemoryCardDrive *m_drive;
    /* 0x2C */ TMemoryCardHeader *m_header;
    /* The file name of the operations, printed from m_baseFileName. */
    /* 0x30 */ char m_fileName[0x80];
    /* The file buffer: the header block, then the save data (m_saveData), m_fileSize bytes. */
    /* 0x0B0 */ u8 *m_fileBuffer;
    /* Extra slot buffers that ExecExistNum reads into when non-null (never set in this file). */
    /* 0x0B4 */ u8 *m_exWork;
    /* 0x0B8 */ SAVEDATA *m_saveData;
    /* The current operation, MC_MODE_NONE when none runs. */
    /* 0x0BC */ eMC_MODE m_mode;
    /* The step of the current operation. */
    /* 0x0C0 */ eMC_SUBMODE m_subMode;
    /* The file count of the last listing. */
    /* 0x0C4 */ int m_existCount;
    /* The slot index of ExecExistNum. */
    /* 0x0C8 */ int m_slotIndex;
    /* The result of the last operation (Result values: the drive's result, RESULT_CORRUPT when the
     * stored digest does not match, RESULT_ID_MISMATCH when the save's ID differs, RESULT_OK on
     * success). */
    /* 0x0CC */ int m_result;
    /* The header block's size rounded up to 32 bytes. */
    /* 0x0D0 */ int m_headerSize;
    /* The file size: the header block and the save data rounded up to 0x2000 bytes (unsigned in
     * the PS2 release (SLUS-21261), where ExecCreate 0x577E80 and the other read/write steps order
     * the m_fileSize and m_drive loads accordingly). */
    /* 0x0D4 */ u32 m_fileSize;
    /* Slot states: SLOT_UNKNOWN at first, then SLOT_NONE (drive result RESULT_NO_FILE),
     * SLOT_VALID (data intact) or SLOT_BROKEN after ExecExistNum. */
    /* 0x0D8 */ SlotState m_slotStates[100];
    /* WRITE_PHASE_CHECK_READ during ExecWrite's check read, WRITE_PHASE_WRITE while writing. */
    /* 0x268 */ u32 m_writePhase;
    /* 0x26C */ const char *m_baseFileName;
    /* The name passed to the listing. */
    /* 0x270 */ const char *m_searchName;
    /* The buffer ExecExistNum reads into. */
    /* 0x274 */ u8 *m_readBuffer;
    /* The save's ID before ExecWrite replaced it. The save gets it back when the write fails. */
    /* 0x278 */ u32 m_previousID;
    /* 0x27C */ bool m_checkID;
};
CHECK_SIZEOF_GC(TMemoryCardCtrl, 0x280);
CHECK_SIZEOF_PS2(TMemoryCardCtrl, 0x150);

/* Namespace and function names (nMemoryCardUtil::CheckMD5, MakeMD5 and Crypt) come from an
 * unstripped PS2 binary of Sonic Heroes, where they perform the same MD5 and DES steps over the
 * save-data record. */
namespace nMemoryCardUtil {
/* Check and write SAVEDATA::digest, the MD5 digest of the rest of the save data (0x1F4C bytes). */
bool CheckMD5(SAVEDATA *save);
void MakeMD5(SAVEDATA *save);
/* Encrypts (encrypt 1) or decrypts (0) the save data in place in 8-byte blocks, leaving its last
 * 4 bytes; does nothing for a null save. */
void Crypt(SAVEDATA *save, int encrypt);
} // namespace nMemoryCardUtil

#endif
