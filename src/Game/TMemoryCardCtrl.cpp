#include "Game/TMemoryCardCtrl.h"

#include "Game/TMemoryCardDrive.h"
#include "Game/TMemoryCardHeader.h"
#include "Game/AllocateMemory.h"
#include "Game/FileManager.h"
#include "Game/GameState.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/gcn.h"
#include <cstdio>
#include <cstring>

static const char *s_iconNames[3] = {"mc_icon01.tp", "mc_icon02.tp", "mc_icon03.tp"};
static const char *s_name = "MemoryCardManager";
static const char s_makerCode[] = "8P";
static const char s_gameCodeJ[4] = {'G', 'U', 'P', 'J'};
static const char s_gameCodeE[4] = {'G', 'U', 'P', 'E'};
static const char s_gameCodeP[4] = {'G', 'U', 'P', 'P'};
/* Full-width Shift-JIS digits; nothing in this game reads this table (Sonic Heroes'
 * GetSJISNUM(int, int) has the same ten digits and writes a number with them). */
static const char *const s_digits[10] = {"０", "１", "２", "３", "４",
                                         "５", "６", "７", "８", "９"};

/* The banner and the three icon textures that Initialize loads, and the game's save data. */
static void *s_banner;
static void *s_icons[3];
/* Set while a create, save or format operation runs (only written in this file; name from an
 * unstripped PS2 binary of Sonic Heroes). */
static bool g_IsWrite;
static UnkObject_800BB74C *s_saveObject;

void TMemoryCardCtrl::Initialize() {
    if (s_banner == 0) {
        s_banner = FileManager::Instance()->Load("mc_bunner_e.tp", 0);
    }
    for (int i = 0; i != 3; i++) {
        if (s_icons[i] == 0) {
            s_icons[i] = FileManager::Instance()->Load(s_iconNames[i], 0);
        }
    }
    s_saveObject = UnkObject_800BB74C::Instance();
}

void TMemoryCardCtrl::Finalize() {
    s_saveObject = 0;
    if (s_banner != 0) {
        FreeMemory(s_banner);
        s_banner = 0;
    }
    for (int i = 0; i != 3; i++) {
        if (s_icons[i] != 0) {
            FreeMemory(s_icons[i]);
            s_icons[i] = 0;
        }
    }
    g_IsWrite = false;
}

Task *TMemoryCardCtrl::Create(Task *parent) {
    return new TMemoryCardCtrl(parent);
}

inline void TMemoryCardCtrl::CreateHeader(const char *title, const char *comment) {
    m_header =
        TMemoryCardHeader::Create(s_banner, 0, s_icons[0], 0, 1, TMemoryCardHeader::ICON_ANIM_LOOP,
                                  TMemoryCardHeader::ICON_SPEED_MIDDLE, title, comment);
}

TMemoryCardCtrl::TMemoryCardCtrl(Task *parent) : Task(parent) {
    m_name = s_name;
    m_fileName[0] = '\0';
    m_mode = MC_MODE_NONE;
    m_subMode = MC_SUBMODE_0;
    m_writePhase = WRITE_PHASE_CHECK_READ;
    m_existCount = 0;
    for (int i = 0; i < 100; i++) {
        SetSlotState(i, SLOT_UNKNOWN);
    }
    m_result = RESULT_OK;
    m_drive = TMemoryCardDrive::Create(0);
    CreateHeader("GAMENAME", "FILEINFO");
    if (m_drive != 0) {
        switch (g_gameState.buildSettings.area) {
        case AREA_US:
            m_drive->SetGameCode(s_makerCode, s_gameCodeE);
            break;
        case AREA_EU:
            m_drive->SetGameCode(s_makerCode, s_gameCodeP);
            break;
        case AREA_JP:
        default:
            m_drive->SetGameCode(s_makerCode, s_gameCodeJ);
            break;
        }
    }
    m_baseFileName = "SHADOWTHEHEDGEHOG";
    m_searchName = "SHADOWTHEHEDGEHOG";
    /* The header block takes whole 32-byte units and the file whole 0x2000-byte card blocks. */
    m_headerSize = (m_header->GetHeaderSize() + 0x1F) & ~0x1F;
    m_fileSize = (m_headerSize + sizeof(UnkObject_801E55E0) + 0x1FFF) & ~0x1FFF;
    m_fileBuffer = (u8 *)AllocateClearedMemory(m_fileSize, 1, HEAP_ETC);
    m_saveData = (UnkObject_801E55E0 *)(m_fileBuffer + m_headerSize);
    m_exWork = 0;
    m_readBuffer = 0;
    m_previousID = 0;
    m_checkID = true;
    SetUpdateWhilePaused();
}

TMemoryCardCtrl::~TMemoryCardCtrl() {
    if (m_fileBuffer != 0) {
        FreeMemory(m_fileBuffer);
    }
    if (m_exWork != 0) {
        FreeMemory(m_exWork);
    }
    if (m_header != 0) {
        delete m_header;
    }
    if (m_drive != 0) {
        delete m_drive;
    }
    g_IsWrite = false;
}

void TMemoryCardCtrl::Update(float dt) {
    if (m_drive != 0) {
        m_drive->Exec();
        if (m_drive->GetDriveErr() != TMemoryCardDrive::RESULT_OK) {
            for (int i = 0; i < 100; i++) {
                SetSlotState(i, SLOT_UNKNOWN);
            }
        }
    }
    switch (m_mode) {
    case MC_MODE_CREATE:
        ExecCreate(m_subMode);
        break;
    case MC_MODE_EXIST:
        ExecExist(m_subMode);
        break;
    case MC_MODE_READ:
        ExecRead(m_subMode);
        break;
    case MC_MODE_READ_CHECK_ID:
        ExecReadCheckID(m_subMode);
        break;
    case MC_MODE_WRITE:
        ExecWrite(m_subMode);
        break;
    case MC_MODE_EXIST_NUM:
        ExecExistNum(m_subMode);
        break;
    case MC_MODE_FORMAT:
        ExecFormat(m_subMode);
        break;
    case MC_MODE_DELETE:
        ExecDelete(m_subMode);
        break;
    case MC_MODE_CHECK_ID:
        ExecCheckID(m_subMode);
        break;
    }
}

bool TMemoryCardCtrl::Req_Read() {
    if (m_mode == MC_MODE_NONE && m_drive->GetStatus() == 0) {
        SetMode(MC_MODE_READ, 0);
        return true;
    }
    return false;
}

bool TMemoryCardCtrl::Req_Write() {
    if (m_mode == MC_MODE_NONE && m_drive->GetStatus() == 0) {
        SetMode(MC_MODE_WRITE, 0);
        return true;
    }
    return false;
}

bool TMemoryCardCtrl::Req_Create() {
    if (m_mode == MC_MODE_NONE && m_drive->GetStatus() == 0) {
        SetMode(MC_MODE_CREATE, 0);
        return true;
    }
    return false;
}

bool TMemoryCardCtrl::Req_Exist() {
    if (m_mode == MC_MODE_NONE && m_drive->GetStatus() == 0) {
        SetMode(MC_MODE_EXIST, 0);
        return true;
    }
    return false;
}

bool TMemoryCardCtrl::Req_Format() {
    if (m_mode == MC_MODE_NONE && m_drive->GetStatus() == 0) {
        SetMode(MC_MODE_FORMAT, 0);
        return true;
    }
    return false;
}

bool TMemoryCardCtrl::Req_Delete() {
    if (m_mode == MC_MODE_NONE && m_drive->GetStatus() == 0) {
        SetMode(MC_MODE_DELETE, 0);
        return true;
    }
    return false;
}

int TMemoryCardCtrl::Get_Exist() const {
    if (m_mode == MC_MODE_NONE) {
        return m_existCount;
    }
    return 0;
}

void TMemoryCardCtrl::ExecCreate(eMC_SUBMODE subMode) {
    switch (subMode) {
    case MC_SUBMODE_0: {
        /* The save object is fetched before psTimer is called. */
        UnkObject_800BB74C *save = s_saveObject;
        save->field_0x0.field_0x1774 = psTimer();
    }
        memset(m_fileBuffer, 0, m_fileSize);
        CreateHeaderTitle();
        m_header->MakeHeader(m_fileBuffer);
        memcpy(m_saveData, &s_saveObject->field_0x0, sizeof(UnkObject_801E55E0));
        nMemoryCardUtil::MakeMD5(m_saveData);
        nMemoryCardUtil::Crypt(m_saveData, 1);
        m_drive->Req_Create(m_fileName, m_fileSize, m_fileBuffer, m_header);
        m_subMode = MC_SUBMODE_1;
        break;
    case MC_SUBMODE_1:
        if (m_drive->GetStatus() == 0) {
            m_result = m_drive->GetResult();
            SetMode(MC_MODE_NONE, 0);
        }
        break;
    }
}

void TMemoryCardCtrl::ExecExist(eMC_SUBMODE subMode) {
    switch (subMode) {
    case MC_SUBMODE_0:
        if (m_drive->GetStatus() == 0) {
            m_drive->Req_FreeBlocks();
            m_subMode = MC_SUBMODE_1;
        }
        break;
    case MC_SUBMODE_1:
        if (m_drive->GetStatus() == 0) {
            m_drive->Req_ExistNum(m_searchName);
            m_subMode = MC_SUBMODE_2;
        }
        break;
    case MC_SUBMODE_2:
        if (m_drive->GetStatus() == 0) {
            if (m_drive->GetResult() == TMemoryCardDrive::RESULT_OK) {
                m_existCount = m_drive->GetResultNum();
            } else {
                m_existCount = 0;
            }
            m_result = m_drive->GetResult();
            SetMode(MC_MODE_NONE, 0);
        }
        break;
    }
}

void TMemoryCardCtrl::ExecExistNum(eMC_SUBMODE subMode) {
    switch (subMode) {
    case MC_SUBMODE_0:
        if (m_exWork == 0) {
            m_readBuffer = m_fileBuffer;
        } else {
            m_readBuffer = m_exWork + m_fileSize * m_slotIndex;
        }
        m_drive->Req_Read(m_fileName, m_fileSize, m_readBuffer);
        m_subMode = MC_SUBMODE_1;
        break;
    case MC_SUBMODE_1:
        if (m_drive->GetStatus() == 0) {
            UnkObject_801E55E0 *save = (UnkObject_801E55E0 *)(m_readBuffer + m_headerSize);

            switch (m_drive->GetResult()) {
            case TMemoryCardDrive::RESULT_OK:
                nMemoryCardUtil::Crypt(save, 0);
                if (!nMemoryCardUtil::CheckMD5(save)) {
                    SetSlotState(m_slotIndex, SLOT_BROKEN);
                } else {
                    SetSlotState(m_slotIndex, SLOT_VALID);
                }
                m_result = RESULT_OK;
                break;
            case TMemoryCardDrive::RESULT_NO_FILE:
                SetSlotState(m_slotIndex, SLOT_NONE);
                m_result = RESULT_OK;
                break;
            default:
                SetSlotState(m_slotIndex, SLOT_BROKEN);
                m_result = m_drive->GetResult();
                break;
            }
            SetMode(MC_MODE_NONE, 0);
        }
        break;
    }
}

void TMemoryCardCtrl::ExecFormat(eMC_SUBMODE subMode) {
    switch (subMode) {
    case MC_SUBMODE_0:
        m_drive->Req_Format();
        m_subMode = MC_SUBMODE_1;
        break;
    case MC_SUBMODE_1:
        if (m_drive->GetStatus() == 0) {
            m_result = m_drive->GetResult();
            SetMode(MC_MODE_NONE, 0);
        }
        break;
    }
}

void TMemoryCardCtrl::ExecRead(eMC_SUBMODE subMode) {
    switch (subMode) {
    case MC_SUBMODE_0:
        m_drive->Req_Read(m_fileName, m_fileSize, m_fileBuffer);
        m_subMode = MC_SUBMODE_1;
        break;
    case MC_SUBMODE_1:
        if (m_drive->GetStatus() == 0) {
            switch (m_drive->GetResult()) {
            case TMemoryCardDrive::RESULT_OK: {
                UnkObject_801E55E0 *save = m_saveData;

                nMemoryCardUtil::Crypt(save, 0);
                if (!nMemoryCardUtil::CheckMD5(save)) {
                    m_result = RESULT_CORRUPT;
                } else {
                    memcpy(&s_saveObject->field_0x0, save, sizeof(UnkObject_801E55E0));
                    m_result = RESULT_OK;
                }
                SetMode(MC_MODE_NONE, 0);
                break;
            }
            default:
                m_result = m_drive->GetResult();
                SetMode(MC_MODE_NONE, 0);
                break;
            }
        }
        break;
    }
}

void TMemoryCardCtrl::ExecReadCheckID(eMC_SUBMODE subMode) {
    switch (subMode) {
    case MC_SUBMODE_0:
        m_drive->Req_Read(m_fileName, m_fileSize, m_fileBuffer);
        m_subMode = MC_SUBMODE_1;
        break;
    case MC_SUBMODE_1:
        if (m_drive->GetStatus() == 0) {
            switch (m_drive->GetResult()) {
            case TMemoryCardDrive::RESULT_OK: {
                UnkObject_801E55E0 *save = m_saveData;

                nMemoryCardUtil::Crypt(save, 0);
                if (!nMemoryCardUtil::CheckMD5(save)) {
                    m_result = RESULT_CORRUPT;
                } else if (save->field_0x1774 != s_saveObject->field_0x0.field_0x1774) {
                    /* The operation ends here and again below. */
                    m_result = RESULT_ID_MISMATCH;
                    SetMode(MC_MODE_NONE, 0);
                } else {
                    memcpy(&s_saveObject->field_0x0, save, sizeof(UnkObject_801E55E0));
                    m_result = RESULT_OK;
                }
                SetMode(MC_MODE_NONE, 0);
                break;
            }
            default:
                m_result = m_drive->GetResult();
                SetMode(MC_MODE_NONE, 0);
                break;
            }
        }
        break;
    }
}

void TMemoryCardCtrl::ExecWrite(eMC_SUBMODE subMode) {
    /* First read the file and check that it is intact and, while m_checkID is set, that it has the
     * save's ID; then write. */
    if (m_writePhase == WRITE_PHASE_CHECK_READ) {
        switch (subMode) {
        case MC_SUBMODE_0:
            m_drive->Req_Read(m_fileName, m_fileSize, m_fileBuffer);
            m_subMode = MC_SUBMODE_1;
            break;
        case MC_SUBMODE_1:
            if (m_drive->GetStatus() == 0) {
                switch (m_drive->GetResult()) {
                case TMemoryCardDrive::RESULT_OK: {
                    UnkObject_801E55E0 *save = m_saveData;

                    nMemoryCardUtil::Crypt(save, 0);
                    if (!nMemoryCardUtil::CheckMD5(save)) {
                        m_result = RESULT_CORRUPT;
                        SetMode(MC_MODE_NONE, 0);
                    } else if (m_checkID &&
                               save->field_0x1774 != s_saveObject->field_0x0.field_0x1774) {
                        m_result = RESULT_ID_MISMATCH;
                        SetMode(MC_MODE_NONE, 0);
                    } else {
                        m_subMode = MC_SUBMODE_0;
                        m_writePhase = WRITE_PHASE_WRITE;
                    }
                    break;
                }
                default:
                    m_result = m_drive->GetResult();
                    SetMode(MC_MODE_NONE, 0);
                    break;
                }
            }
            break;
        }
    }
    if (m_writePhase == WRITE_PHASE_WRITE) {
        switch (m_subMode) {
        case MC_SUBMODE_0:
            m_previousID = s_saveObject->field_0x0.field_0x1774;
            {
                /* The save object is fetched before psTimer is called. */
                UnkObject_800BB74C *save = s_saveObject;
                save->field_0x0.field_0x1774 = psTimer();
            }
            memset(m_fileBuffer, 0, m_fileSize);
            CreateHeaderTitle();
            m_header->MakeHeader(m_fileBuffer);
            memcpy(m_saveData, &s_saveObject->field_0x0, sizeof(UnkObject_801E55E0));
            nMemoryCardUtil::MakeMD5(m_saveData);
            nMemoryCardUtil::Crypt(m_saveData, 1);
            m_drive->Req_Write(m_fileName, m_fileSize, m_fileBuffer, m_header);
            m_subMode = MC_SUBMODE_1;
            break;
        case MC_SUBMODE_1:
            if (m_drive->GetStatus() == 0) {
                switch (m_drive->GetResult()) {
                case TMemoryCardDrive::RESULT_OK:
                    m_result = RESULT_OK;
                    SetMode(MC_MODE_NONE, 0);
                    break;
                default:
                    s_saveObject->field_0x0.field_0x1774 = m_previousID;
                    m_result = m_drive->GetResult();
                    SetMode(MC_MODE_NONE, 0);
                    break;
                }
            }
            break;
        }
    }
}

void TMemoryCardCtrl::ExecDelete(eMC_SUBMODE subMode) {
    switch (subMode) {
    case MC_SUBMODE_0:
        m_drive->Req_Delete(m_fileName);
        m_subMode = MC_SUBMODE_1;
        break;
    case MC_SUBMODE_1:
        if (m_drive->GetStatus() == 0) {
            m_result = m_drive->GetResult();
            SetMode(MC_MODE_NONE, 0);
        }
        break;
    }
}

void TMemoryCardCtrl::ExecCheckID(eMC_SUBMODE subMode) {
    switch (subMode) {
    case MC_SUBMODE_0:
        m_drive->Req_Read(m_fileName, m_fileSize, m_fileBuffer);
        m_subMode = MC_SUBMODE_1;
        break;
    case MC_SUBMODE_1:
        if (m_drive->GetStatus() == 0) {
            switch (m_drive->GetResult()) {
            case TMemoryCardDrive::RESULT_OK: {
                UnkObject_801E55E0 *save = m_saveData;

                nMemoryCardUtil::Crypt(save, 0);
                if (!nMemoryCardUtil::CheckMD5(save)) {
                    m_result = RESULT_CORRUPT;
                } else if (m_checkID &&
                           save->field_0x1774 != s_saveObject->field_0x0.field_0x1774) {
                    m_result = RESULT_ID_MISMATCH;
                } else {
                    m_result = RESULT_OK;
                }
                SetMode(MC_MODE_NONE, 0);
                break;
            }
            default:
                m_result = m_drive->GetResult();
                SetMode(MC_MODE_NONE, 0);
                break;
            }
        }
        break;
    }
}

void TMemoryCardCtrl::SetMode(eMC_MODE mode, int slot) {
    m_mode = mode;
    m_subMode = MC_SUBMODE_0;
    m_writePhase = WRITE_PHASE_CHECK_READ;
    g_IsWrite = false;
    switch (mode) {
    case MC_MODE_CREATE:
        g_IsWrite = true;
        m_slotIndex = 0;
        break;
    case MC_MODE_WRITE:
        g_IsWrite = true;
        m_slotIndex = 0;
        break;
    case MC_MODE_READ:
    case MC_MODE_READ_CHECK_ID:
    case MC_MODE_DELETE:
    case MC_MODE_CHECK_ID:
        m_slotIndex = 0;
        break;
    case MC_MODE_EXIST:
        m_existCount = 0;
        m_slotIndex = 0;
        for (int i = 0; i < 100; i++) {
            SetSlotState(i, SLOT_UNKNOWN);
        }
        break;
    case MC_MODE_EXIST_NUM:
        m_slotIndex = slot;
        break;
    case MC_MODE_FORMAT:
        g_IsWrite = true;
        m_slotIndex = 0;
        break;
    }
    sprintf(m_fileName, "%s", m_baseFileName);
}

int TMemoryCardCtrl::GetStatus() const {
    return m_mode != MC_MODE_NONE ? 1 : 0;
}

int TMemoryCardCtrl::GetResult() const {
    return m_result;
}

bool TMemoryCardCtrl::CheckEnough() const {
    return m_drive->DriveInfo_CheckFree(m_fileSize);
}

void TMemoryCardCtrl::SetCheckID(bool flag) {
    m_checkID = flag;
}

int TMemoryCardCtrl::DriveErr() const {
    return m_drive->GetDriveErr();
}

void TMemoryCardCtrl::CreateHeaderTitle() {
    char comment[0x40];
    char title[0x40];

    if (m_header != 0) {
        delete m_header;
    }
    if (g_gameState.buildSettings.area == AREA_JP) {
        sprintf(title, "シャドウ・ザ・ヘッジホッグ");
        sprintf(comment, "ゲームデータ");
    } else {
        sprintf(title, "SHADOW THE HEDGEHOG");
        sprintf(comment, "GAME DATA");
    }
    CreateHeader(title, comment);
}
