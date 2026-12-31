#include "Game/SaveCycle/TMemoryCardDrive.h"

#include "Game/SaveCycle/TMemoryCardHeader.h"

#include <cstring>

TMemoryCardDrive *TMemoryCardDrive::Create(int channel) {
    if (channel < 0 || channel >= 2) {
        return NULL;
    }
    return new TMemoryCardDrive(channel);
}

TMemoryCardDrive::TMemoryCardDrive(int channel) {
    m_work = new TMemoryCardDriveWork;
#ifndef SHADOW_MATCHING
    /* The listing compares the status codes even when the first slot it reads is empty and
     * CARDGetStatus has written nothing yet (see ExecExistNum). */
    memset(&m_work->stat, 0, sizeof(m_work->stat));
#endif
    if (channel < 0) {
        channel = 0;
    } else if (channel >= 2) {
        channel = 1;
    }
    m_channel = channel;
    m_driveErr = RESULT_OK;
    m_mode = MODE_INIT_PROBE;
    m_modeStarted = 0;
    m_status = 0;
    m_requestKind = REQ_NONE;
    m_result = RESULT_NO_CARD;
    m_openFlags = 0;
    m_dataSize = 0;
    m_dataBuffer = NULL;
    m_header = NULL;
    m_freeBytes = 0;
    m_freeFiles = 0;
}

TMemoryCardDrive::~TMemoryCardDrive() {
    if (m_openFlags & OPEN_FLAG_MOUNTED) {
        CARDUnmount(m_channel);
    }
    if (m_openFlags & OPEN_FLAG_FILE_OPEN) {
        CARDClose(&m_work->fileInfo);
    }
    m_openFlags = 0;
    if (m_work) {
        delete m_work;
    }
}

int TMemoryCardDrive::GetDriveErr() const {
    return m_driveErr;
}

int TMemoryCardDrive::GetStatus() const {
    return m_status;
}

int TMemoryCardDrive::GetResult() const {
    return m_result;
}

int TMemoryCardDrive::GetResultNum() const {
    return m_work->resultNum;
}

bool TMemoryCardDrive::DriveInfo_CheckFree(int size) const {
    bool enough = false;

    if (m_freeBytes >= size && m_freeFiles > 0) {
        enough = true;
    }
    return enough;
}

bool TMemoryCardDrive::StartRequest(int kind) {
    if (m_status == 0 && StartMode(MODE_MOUNT)) {
        m_status = 1;
        m_requestKind = kind;
        m_result = RESULT_BUSY;
        return true;
    }
    return false;
}

bool TMemoryCardDrive::Req_Format() {
    if (StartRequest(REQ_FORMAT)) {
        m_modeStarted = 1;
        m_mode = MODE_MOUNT;
        return true;
    }
    return false;
}

bool TMemoryCardDrive::Req_Create(const char *name, int size, void *buffer,
                                  TMemoryCardHeader *header) {
    if (StartRequest(REQ_CREATE)) {
        strncpy(m_work->fileName, name, CARD_FILENAME_MAX);
        m_dataSize = size;
        m_dataBuffer = buffer;
        m_header = header;
        m_modeStarted = 1;
        m_mode = MODE_MOUNT;
        return true;
    }
    return false;
}

bool TMemoryCardDrive::Req_Delete(const char *name) {
    if (StartRequest(REQ_DELETE)) {
        strncpy(m_work->fileName, name, CARD_FILENAME_MAX);
        m_modeStarted = 1;
        m_mode = MODE_MOUNT;
        return true;
    }
    return false;
}

bool TMemoryCardDrive::Req_Read(const char *name, int size, void *buffer) {
    if (StartRequest(REQ_READ)) {
        strncpy(m_work->fileName, name, CARD_FILENAME_MAX);
        m_dataSize = size;
        m_dataBuffer = buffer;
        m_modeStarted = 1;
        m_mode = MODE_MOUNT;
        return true;
    }
    return false;
}

bool TMemoryCardDrive::Req_Write(const char *name, int size, void *buffer,
                                 TMemoryCardHeader *header) {
    if (StartRequest(REQ_WRITE)) {
        strncpy(m_work->fileName, name, CARD_FILENAME_MAX);
        m_dataSize = size;
        m_dataBuffer = buffer;
        m_modeStarted = 1;
        m_mode = MODE_MOUNT;
        return true;
    }
    return false;
}

bool TMemoryCardDrive::Req_ExistNum(const char *name) {
    if (StartRequest(REQ_EXIST_NUM)) {
        strncpy(m_work->fileName, name, CARD_FILENAME_MAX);
        m_work->resultNum = 0;
        m_work->searchFileNo = 0;
        m_modeStarted = 1;
        m_mode = MODE_MOUNT;
        return true;
    }
    return false;
}

bool TMemoryCardDrive::Req_FreeBlocks() {
    if (StartRequest(REQ_FREE_BLOCKS)) {
        m_modeStarted = 1;
        m_mode = MODE_MOUNT;
        return true;
    }
    return false;
}

bool TMemoryCardDrive::StartMode(int mode) {
    bool started = true;

    switch (mode) {
    case MODE_INIT_PROBE:
    case MODE_INSERTED:
    case MODE_REMOVED:
        break;
    case MODE_MOUNT:
        started = StartMount();
        break;
    case MODE_CHECK:
        started = StartCheck();
        break;
    case MODE_OPEN:
        started = StartOpen();
        break;
    case MODE_GET_STATUS:
        started = StartGetStatus();
        break;
    case MODE_FORMAT:
        started = StartFormat();
        break;
    case MODE_CREATE:
        started = StartCreate();
        break;
    case MODE_DELETE:
        started = StartDelete();
        break;
    case MODE_READ:
        started = StartRead();
        break;
    case MODE_WRITE:
        started = StartWrite();
        break;
    case MODE_FREE_BLOCKS:
        started = StartFreeBlocks();
        break;
    case MODE_SET_STATUS:
        started = StartSetStatus();
        break;
    case MODE_EXIST_NUM:
        started = StartExistNum();
        break;
    }
    return started;
}

void TMemoryCardDrive::ExecMode(int mode) {
    switch (mode) {
    case MODE_INIT_PROBE:
        ExecInitProbe();
        break;
    case MODE_INSERTED:
        ExecInserted();
        break;
    case MODE_REMOVED:
        ExecRemoved();
        break;
    case MODE_MOUNT:
        ExecMount();
        break;
    case MODE_CHECK:
        ExecCheck();
        break;
    case MODE_OPEN:
        ExecOpen();
        break;
    case MODE_GET_STATUS:
        ExecGetStatus();
        break;
    case MODE_FORMAT:
        ExecFormat();
        break;
    case MODE_CREATE:
        ExecCreate();
        break;
    case MODE_DELETE:
        ExecDelete();
        break;
    case MODE_READ:
        ExecRead();
        break;
    case MODE_WRITE:
        ExecWrite();
        break;
    case MODE_FREE_BLOCKS:
        ExecFreeBlocks();
        break;
    case MODE_SET_STATUS:
        ExecSetStatus();
        break;
    case MODE_EXIST_NUM:
        ExecExistNum();
        break;
    }
}

int TMemoryCardDrive::Exec() {
    if (m_modeStarted == 0) {
        if (StartMode(m_mode)) {
            m_modeStarted = 1;
            ExecMode(m_mode);
        }
    } else {
        ExecMode(m_mode);
    }
    return m_status;
}

void TMemoryCardDrive::SetMode(int mode) {
    if (StartMode(mode)) {
        m_modeStarted = 1;
        m_mode = mode;
    } else {
        m_modeStarted = 0;
        m_mode = mode;
    }
}

void TMemoryCardDrive::EndRequestSuccess() {
    m_status = 0;
    m_requestKind = REQ_NONE;
    m_result = RESULT_OK;
    if (m_openFlags & OPEN_FLAG_MOUNTED) {
        CARDUnmount(m_channel);
    }
    if (m_openFlags & OPEN_FLAG_FILE_OPEN) {
        CARDClose(&m_work->fileInfo);
    }
    m_openFlags = 0;
    SetMode(MODE_INSERTED);
}

void TMemoryCardDrive::EndRequestError() {
    m_status = 0;
    m_requestKind = REQ_NONE;
    if (m_openFlags & OPEN_FLAG_MOUNTED) {
        CARDUnmount(m_channel);
    }
    if (m_openFlags & OPEN_FLAG_FILE_OPEN) {
        CARDClose(&m_work->fileInfo);
    }
    m_openFlags = 0;
    SetMode(MODE_REMOVED);
}

void TMemoryCardDrive::HandleCardError(s32 cardResult) {
    int result;

    switch (cardResult) {
    case CARD_RESULT_NOPERM:
    case CARD_RESULT_FATAL_ERROR:
        result = RESULT_ERROR;
        break;
    case CARD_RESULT_WRONGDEVICE:
        result = RESULT_WRONG_DEVICE;
        break;
    case CARD_RESULT_NOCARD:
        result = RESULT_NO_CARD;
        break;
    case CARD_RESULT_IOERROR:
    case CARD_RESULT_BROKEN:
        result = RESULT_BROKEN;
        break;
    case CARD_RESULT_ENCODING:
        result = RESULT_WRONG_ENCODING;
        break;
    case CARD_RESULT_NOFILE:
        result = RESULT_NO_FILE;
        break;
    default:
        result = RESULT_ERROR;
        break;
    }
    m_result = result;
    EndRequestError();
}

bool TMemoryCardDrive::CheckDriveRemoved() {
    s32 probe = Probe();
    int driveErr;

    switch (probe) {
    default:
    case CARD_RESULT_FATAL_ERROR:
        driveErr = RESULT_ERROR;
        break;
    case CARD_RESULT_BUSY:
    case CARD_RESULT_NOCARD:
        driveErr = RESULT_NO_CARD;
        break;
    case CARD_RESULT_WRONGDEVICE:
        driveErr = RESULT_WRONG_DEVICE;
        break;
    case CARD_RESULT_READY:
        driveErr = RESULT_OK;
        break;
    }
    m_driveErr = driveErr;
    if (probe != CARD_RESULT_READY) {
        m_result = m_driveErr;
        EndRequestError();
        return true;
    }
    return false;
}

void TMemoryCardDrive::ExecInitProbe() {
    s32 probe = Probe();
    int driveErr;

    switch (probe) {
    default:
    case CARD_RESULT_FATAL_ERROR:
        driveErr = RESULT_ERROR;
        break;
    case CARD_RESULT_BUSY:
    case CARD_RESULT_NOCARD:
        driveErr = RESULT_NO_CARD;
        break;
    case CARD_RESULT_WRONGDEVICE:
        driveErr = RESULT_WRONG_DEVICE;
        break;
    case CARD_RESULT_READY:
        driveErr = RESULT_OK;
        break;
    }
    m_driveErr = driveErr;
    if (probe == CARD_RESULT_READY) {
        SetMode(MODE_INSERTED);
    } else if (probe == CARD_RESULT_BUSY) {
        SetMode(MODE_REMOVED);
    }
}

void TMemoryCardDrive::ExecInserted() {
    s32 probe = Probe();
    int driveErr;

    switch (probe) {
    default:
    case CARD_RESULT_FATAL_ERROR:
        driveErr = RESULT_ERROR;
        break;
    case CARD_RESULT_BUSY:
    case CARD_RESULT_NOCARD:
        driveErr = RESULT_NO_CARD;
        break;
    case CARD_RESULT_WRONGDEVICE:
        driveErr = RESULT_WRONG_DEVICE;
        break;
    case CARD_RESULT_READY:
        driveErr = RESULT_OK;
        break;
    }
    m_driveErr = driveErr;
    if (probe != CARD_RESULT_READY) {
        SetMode(MODE_REMOVED);
    }
}

void TMemoryCardDrive::ExecRemoved() {
    s32 probe = Probe();
    int driveErr;

    switch (probe) {
    default:
    case CARD_RESULT_FATAL_ERROR:
        driveErr = RESULT_ERROR;
        break;
    case CARD_RESULT_BUSY:
    case CARD_RESULT_NOCARD:
        driveErr = RESULT_NO_CARD;
        break;
    case CARD_RESULT_WRONGDEVICE:
        driveErr = RESULT_WRONG_DEVICE;
        break;
    case CARD_RESULT_READY:
        driveErr = RESULT_OK;
        break;
    }
    m_driveErr = driveErr;
    if (probe == CARD_RESULT_READY) {
        SetMode(MODE_INSERTED);
    }
}

bool TMemoryCardDrive::StartMount() {
    if (Probe() != CARD_RESULT_READY) {
        return false;
    }
    return CARDMountAsync(m_channel, m_work->workArea, NULL, NULL) != CARD_RESULT_BUSY;
}

void TMemoryCardDrive::ExecMount() {
    s32 result;

    if (CheckDriveRemoved()) {
        return;
    }
    result = CARDGetResultCode(m_channel);
    if (result == CARD_RESULT_BUSY) {
        return;
    }
    switch (result) {
    case CARD_RESULT_READY:
    case CARD_RESULT_BROKEN:
    case CARD_RESULT_ENCODING:
        m_openFlags |= OPEN_FLAG_MOUNTED;
        break;
    default:
        m_openFlags &= ~OPEN_FLAG_MOUNTED;
        break;
    }
    if (result == CARD_RESULT_READY || result == CARD_RESULT_BROKEN) {
        SetMode(MODE_CHECK);
    } else if (m_requestKind == REQ_FORMAT && result == CARD_RESULT_ENCODING) {
        SetMode(MODE_FORMAT);
    } else {
        HandleCardError(result);
    }
}

bool TMemoryCardDrive::StartCheck() {
    if (Probe() != CARD_RESULT_READY) {
        return false;
    }
    return CARDCheckAsync(m_channel, NULL) != CARD_RESULT_BUSY;
}

void TMemoryCardDrive::ExecCheck() {
    s32 result;

    if (CheckDriveRemoved()) {
        return;
    }
    result = CARDGetResultCode(m_channel);
    if (result == CARD_RESULT_BUSY) {
        return;
    }
    if (result == CARD_RESULT_READY) {
        switch (m_requestKind) {
        case REQ_NONE:
            m_result = RESULT_ERROR;
            EndRequestError();
            break;
        case REQ_FORMAT:
            SetMode(MODE_FORMAT);
            break;
        case REQ_FREE_BLOCKS:
            SetMode(MODE_FREE_BLOCKS);
            break;
        case REQ_READ:
        case REQ_WRITE:
            SetMode(MODE_OPEN);
            break;
        case REQ_CREATE:
            SetMode(MODE_CREATE);
            break;
        case REQ_DELETE:
            SetMode(MODE_DELETE);
            break;
        case REQ_EXIST_NUM:
            SetMode(MODE_EXIST_NUM);
            break;
        }
#if defined(VERSION_GUPE8P)
    } else {
        /* USA treats every check error as a broken card. */
        if (m_requestKind == REQ_FORMAT) {
            SetMode(MODE_FORMAT);
        } else {
            m_result = RESULT_UNFORMATTED;
            EndRequestError();
        }
    }
#else
    } else if (result == CARD_RESULT_BROKEN) {
        if (m_requestKind == REQ_FORMAT) {
            SetMode(MODE_FORMAT);
        } else {
            m_result = RESULT_UNFORMATTED;
            EndRequestError();
        }
    } else {
        HandleCardError(result);
    }
#endif
}

bool TMemoryCardDrive::StartOpen() {
    s32 result;

    if (Probe() != CARD_RESULT_READY) {
        return false;
    }
    result = CARDOpen(m_channel, m_work->fileName, &m_work->fileInfo);
    if (result == CARD_RESULT_READY) {
        m_openFlags |= OPEN_FLAG_FILE_OPEN;
    } else {
        m_openFlags &= ~OPEN_FLAG_FILE_OPEN;
    }
    return result != CARD_RESULT_BUSY;
}

void TMemoryCardDrive::ExecOpen() {
    s32 result;

    if (CheckDriveRemoved()) {
        return;
    }
    if (m_openFlags & OPEN_FLAG_FILE_OPEN) {
        result = CARDGetResultCode(m_channel);
    } else {
        result = CARDOpen(m_channel, m_work->fileName, &m_work->fileInfo);
    }
    if (result == CARD_RESULT_BUSY) {
        return;
    }
    if (result == CARD_RESULT_READY) {
        m_openFlags |= OPEN_FLAG_FILE_OPEN;
        m_work->fileNo = CARDGetFileNo(&m_work->fileInfo);
        /* Only the read and write requests go on from an open file. REQ_CREATE falls to the
         * default; the original lists REQ_NONE, REQ_FORMAT, REQ_DELETE and REQ_FREE_BLOCKS with
         * it. */
        switch (m_requestKind) {
        default:
        case REQ_NONE:
        case REQ_FORMAT:
        case REQ_DELETE:
        case REQ_FREE_BLOCKS:
            m_result = RESULT_ERROR;
            EndRequestError();
            break;
        case REQ_READ:
        case REQ_WRITE:
            SetMode(MODE_GET_STATUS);
            break;
        }
    } else {
        HandleCardError(result);
    }
}

bool TMemoryCardDrive::StartGetStatus() {
    s32 result;

    if (Probe() != CARD_RESULT_READY) {
        return false;
    }
    result = CARDGetStatus(m_channel, m_work->fileNo, &m_work->stat);
    if (result == CARD_RESULT_READY) {
        m_openFlags |= OPEN_FLAG_STATUS_VALID;
    } else {
        m_openFlags &= ~OPEN_FLAG_STATUS_VALID;
    }
    return result != CARD_RESULT_BUSY;
}

void TMemoryCardDrive::ExecGetStatus() {
    s32 result;

    if (CheckDriveRemoved()) {
        return;
    }
    if (m_openFlags & OPEN_FLAG_STATUS_VALID) {
        result = CARDGetResultCode(m_channel);
    } else {
        result = CARDGetStatus(m_channel, m_work->fileNo, &m_work->stat);
    }
    if (result == CARD_RESULT_BUSY) {
        return;
    }
    if (result == CARD_RESULT_READY) {
        m_openFlags |= OPEN_FLAG_STATUS_VALID;
        switch (m_requestKind) {
        default:
        case REQ_DELETE:
        case REQ_FREE_BLOCKS:
            m_result = RESULT_ERROR;
            EndRequestError();
            break;
        case REQ_CREATE:
            SetMode(MODE_WRITE);
            break;
        case REQ_READ:
        case REQ_WRITE:
            if (m_work->stat.iconAddr == 0xFFFFFFFF) {
                m_result = RESULT_CORRUPT;
                EndRequestError();
            } else if (m_requestKind == REQ_READ) {
                SetMode(MODE_READ);
            } else {
                SetMode(MODE_WRITE);
            }
            break;
        }
    } else {
        HandleCardError(result);
    }
}

bool TMemoryCardDrive::StartFormat() {
    if (Probe() != CARD_RESULT_READY) {
        return false;
    }
    return CARDFormatAsync(m_channel, NULL) != CARD_RESULT_BUSY;
}

void TMemoryCardDrive::ExecFormat() {
    s32 result;

    if (CheckDriveRemoved()) {
        return;
    }
    result = CARDGetResultCode(m_channel);
    if (result == CARD_RESULT_BUSY) {
        return;
    }
    if (result == CARD_RESULT_READY) {
        if (m_requestKind == REQ_FORMAT) {
            EndRequestSuccess();
        } else {
            m_result = RESULT_ERROR;
            EndRequestError();
        }
    } else {
        HandleCardError(result);
    }
}

bool TMemoryCardDrive::StartCreate() {
    TMemoryCardDriveWork *file;

    if (Probe() != CARD_RESULT_READY) {
        return false;
    }
    file = m_work;
    return CARDCreateAsync(m_channel, file->fileName, m_dataSize, &file->fileInfo, NULL) !=
           CARD_RESULT_BUSY;
}

void TMemoryCardDrive::ExecCreate() {
    s32 result;

    if (CheckDriveRemoved()) {
        return;
    }
    result = CARDGetResultCode(m_channel);
    if (result == CARD_RESULT_BUSY) {
        return;
    }
    if (result == CARD_RESULT_READY) {
        SetMode(MODE_GET_STATUS);
        m_openFlags |= OPEN_FLAG_FILE_OPEN;
        m_work->fileNo = CARDGetFileNo(&m_work->fileInfo);
        return;
    }
    switch (result) {
    case CARD_RESULT_EXIST:
        m_result = RESULT_EXIST;
        EndRequestError();
        break;
    case CARD_RESULT_NOENT:
    case CARD_RESULT_INSSPACE:
        m_result = RESULT_NO_SPACE;
        EndRequestError();
        break;
    case CARD_RESULT_NAMETOOLONG:
        m_result = RESULT_ERROR;
        EndRequestError();
        break;
    default:
        HandleCardError(result);
        break;
    }
}

bool TMemoryCardDrive::StartDelete() {
    if (Probe() != CARD_RESULT_READY) {
        return false;
    }
    return CARDDeleteAsync(m_channel, m_work->fileName, NULL) != CARD_RESULT_BUSY;
}

void TMemoryCardDrive::ExecDelete() {
    s32 result;

    if (CheckDriveRemoved()) {
        return;
    }
    result = CARDGetResultCode(m_channel);
    if (result == CARD_RESULT_BUSY) {
        return;
    }
    if (result == CARD_RESULT_READY) {
        if (m_requestKind == REQ_DELETE) {
            EndRequestSuccess();
        } else {
            m_result = RESULT_ERROR;
            EndRequestError();
        }
    } else {
        HandleCardError(result);
    }
}

bool TMemoryCardDrive::StartRead() {
    if (Probe() != CARD_RESULT_READY) {
        return false;
    }
    return CARDReadAsync(&m_work->fileInfo, m_dataBuffer, m_dataSize, 0, NULL) != CARD_RESULT_BUSY;
}

void TMemoryCardDrive::ExecRead() {
    s32 result;

    if (CheckDriveRemoved()) {
        return;
    }
    result = CARDGetResultCode(m_channel);
    if (result == CARD_RESULT_BUSY) {
        return;
    }
    if (result == CARD_RESULT_READY) {
        if (m_requestKind == REQ_READ) {
            EndRequestSuccess();
        } else {
            m_result = RESULT_ERROR;
            EndRequestError();
        }
    } else {
        HandleCardError(result);
    }
}

bool TMemoryCardDrive::StartWrite() {
    if (Probe() != CARD_RESULT_READY) {
        return false;
    }
    return CARDWriteAsync(&m_work->fileInfo, m_dataBuffer, m_dataSize, 0, NULL) != CARD_RESULT_BUSY;
}

void TMemoryCardDrive::ExecWrite() {
    s32 result;

    if (CheckDriveRemoved()) {
        return;
    }
    result = CARDGetResultCode(m_channel);
    if (result == CARD_RESULT_BUSY) {
        return;
    }
    if (result == CARD_RESULT_READY) {
        if (m_requestKind == REQ_CREATE) {
            CARDStat *stat = &m_work->stat;
            int iconSpeed;
            int i;

            CARDSetCommentAddress(stat, m_header->m_commentOffset);
            CARDSetBannerFormat(stat, m_header->GetBannerFormat());
            CARDSetIconAddress(stat, m_header->m_bannerOffset);
            iconSpeed = m_header->GetIconSpeed();
            for (i = 0; i < m_header->m_iconCount; i++) {
                CARDSetIconFormat(stat, i, m_header->GetIconFormat());
                CARDSetIconSpeed(stat, i, iconSpeed);
            }
            CARDSetIconSpeed(stat, m_header->m_iconCount, CARD_STAT_SPEED_END);
            CARDSetIconAnim(stat, m_header->GetIconAnim());
            SetMode(MODE_SET_STATUS);
        } else if (m_requestKind == REQ_WRITE) {
            EndRequestSuccess();
        } else {
            m_result = RESULT_ERROR;
            EndRequestError();
        }
    } else {
        HandleCardError(result);
    }
}

bool TMemoryCardDrive::StartFreeBlocks() {
    return Probe() == CARD_RESULT_READY;
}

void TMemoryCardDrive::ExecFreeBlocks() {
    s32 bytesNotUsed;
    s32 filesNotUsed;
    s32 result;

    if (CheckDriveRemoved()) {
        return;
    }
    result = CARDFreeBlocks(m_channel, &bytesNotUsed, &filesNotUsed);
    if (result == CARD_RESULT_BUSY) {
        return;
    }
    if (result == CARD_RESULT_READY) {
        m_freeBytes = bytesNotUsed;
        m_freeFiles = filesNotUsed;
        if (m_requestKind == REQ_FREE_BLOCKS) {
            EndRequestSuccess();
        } else {
            m_result = RESULT_ERROR;
            EndRequestError();
        }
    } else {
        HandleCardError(result);
    }
}

bool TMemoryCardDrive::StartSetStatus() {
    TMemoryCardDriveWork *file;

    if (Probe() != CARD_RESULT_READY) {
        return false;
    }
    file = m_work;
    return CARDSetStatusAsync(m_channel, file->fileNo, &file->stat, NULL) != CARD_RESULT_BUSY;
}

void TMemoryCardDrive::ExecSetStatus() {
    s32 result;

    if (CheckDriveRemoved()) {
        return;
    }
    result = CARDGetResultCode(m_channel);
    if (result == CARD_RESULT_BUSY) {
        return;
    }
    if (result == CARD_RESULT_READY) {
        if (m_requestKind == REQ_CREATE) {
            EndRequestSuccess();
        } else {
            m_result = RESULT_ERROR;
            EndRequestError();
        }
    } else {
        HandleCardError(result);
    }
}

bool TMemoryCardDrive::StartExistNum() {
    return Probe() == CARD_RESULT_READY;
}

#ifndef SHADOW_MATCHING
/* Whether a card file name contains part. Both are 32-byte fields that need not end in a
 * terminator, so they are searched as terminated copies. */
static bool CardNameContains(const char *name, const char *part) {
    char terminatedName[CARD_FILENAME_MAX + 1];
    char terminatedPart[CARD_FILENAME_MAX + 1];

    memcpy(terminatedName, name, CARD_FILENAME_MAX);
    terminatedName[CARD_FILENAME_MAX] = '\0';
    memcpy(terminatedPart, part, CARD_FILENAME_MAX);
    terminatedPart[CARD_FILENAME_MAX] = '\0';
    return strstr(terminatedName, terminatedPart) != NULL;
}
#endif

void TMemoryCardDrive::ExecExistNum() {
    if (CheckDriveRemoved()) {
        return;
    }
    while (m_work->searchFileNo != CARD_MAX_FILE) {
        TMemoryCardDriveWork *file = m_work;
        s32 result = CARDGetStatus(m_channel, file->searchFileNo, &file->stat);

        if (result == CARD_RESULT_BUSY) {
            return;
        }
        //! @bug An empty slot gives CARD_RESULT_NOFILE without writing stat, so the codes below
        //! are compared with whatever stat held before: unset memory for a first empty slot.
        if (result != CARD_RESULT_NOPERM &&
            memcmp(m_work->company, m_work->stat.company, sizeof(m_work->company)) == 0 &&
            memcmp(m_work->gameName, m_work->stat.gameName, sizeof(m_work->gameName)) == 0) {
            switch (result) {
            case CARD_RESULT_READY:
#ifdef SHADOW_MATCHING
                //! @bug Both names are 32-byte fields without a guaranteed terminator, so
                //! strstr can read past them.
                if (strstr(m_work->stat.fileName, m_work->fileName)) {
                    m_work->resultNum++;
                }
#else
                if (CardNameContains(m_work->stat.fileName, m_work->fileName)) {
                    m_work->resultNum++;
                }
#endif
                break;
            case CARD_RESULT_NOFILE:
                break;
            default:
                m_work->resultNum = 0;
                HandleCardError(result);
                return;
            }
        }
        m_work->searchFileNo++;
    }
    if (m_work->searchFileNo == CARD_MAX_FILE) {
        EndRequestSuccess();
    }
}

void TMemoryCardDrive::SetGameCode(const char *company, const char *game) {
    memcpy(m_work->company, company, sizeof(m_work->company));
    memcpy(m_work->gameName, game, sizeof(m_work->gameName));
}
