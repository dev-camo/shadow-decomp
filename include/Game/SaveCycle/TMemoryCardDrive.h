#ifndef GAME_SAVECYCLE_TMEMORYCARDDRIVE_H
#define GAME_SAVECYCLE_TMEMORYCARDDRIVE_H

#include "layout_check.h"
#include <dolphin/card.h>
#include <dolphin/types.h>
#include <cstdint>

class TMemoryCardHeader;

/* TMemoryCardDriveWork: the card work area and file-operation state owned by TMemoryCardDrive.
 * The class name comes from an unstripped PS2 binary of Sonic Heroes (where TMemoryCardDrive holds
 * TMemoryCardDriveWork * at offset 0x0 and deletes it in ~TMemoryCardDrive); here it has no
 * out-of-line functions and TMemoryCardDrive's constructor builds it inline. Member names are
 * inferred from the GameCube CARD fields and TMemoryCardDrive's methods. */
struct TMemoryCardDriveWork {
    TMemoryCardDriveWork() {
        workAreaBuffer = new u8[CARD_WORKAREA_SIZE + 32];
        workArea =
            reinterpret_cast<void *>((std::uintptr_t(workAreaBuffer) + 31) & ~std::uintptr_t(31));
        for (int i = 0; i < CARD_FILENAME_MAX; i++) {
            fileName[i] = 0;
        }
        fileNo = 0;
        resultNum = 0;
        searchFileNo = 0;
    }
    ~TMemoryCardDriveWork() {
        if (workAreaBuffer) {
            delete[] workAreaBuffer;
        }
    }

    /* 0x00 */ void *workArea;
    /* 0x04 */ u8 *workAreaBuffer;
    /* 0x08 */ char fileName[CARD_FILENAME_MAX];
    /* 0x28 */ CARDFileInfo fileInfo;
    /* 0x3C */ s32 fileNo;
    /* 0x40 */ CARDStat stat;
    /* The number of matching files the listing found. */
    /* 0x0AC */ int resultNum;
    /* The next directory entry the listing reads. */
    /* 0x0B0 */ s32 searchFileNo;
    /* 0x0B4 */ char company[2];
    /* 0x0B6 */ char gameName[4];
};
CHECK_SIZEOF(TMemoryCardDriveWork, 0xBC);

/* TMemoryCardDrive: the memory-card access object that TMemoryCardCtrl owns. The class name and
 * public method names (Create, Exec, Req_Format, Req_Create, Req_Delete, Req_Read, Req_Write,
 * Req_ExistNum, DriveInfo_CheckFree, GetResultNum, GetResult, GetStatus, GetDriveErr and SetMode)
 * come from an unstripped PS2 binary of Sonic Heroes, and the North American Xbox release retains
 * the string "TMemoryCardDrive::ExecCreate() : err %d". The GameCube-only methods (SetGameCode,
 * Req_FreeBlocks and the internal CARD state-machine helpers other than ExecCreate and SetMode),
 * enumerations and member names are inferred from the bodies. It runs one asynchronous card
 * request at a time through the SDK's CARD functions, as a sequence of modes (Mode). Modes
 * MODE_INIT_PROBE to MODE_REMOVED only probe the card. Each mode has a start function, which
 * begins the SDK call, and an exec function, which waits for its result and moves to the next mode
 * or ends the request. */
class TMemoryCardDrive {
  public:
    /* Asynchronous CARD state-machine modes (names inferred from StartMode / ExecMode). */
    enum Mode {
        MODE_INIT_PROBE = 0,
        MODE_INSERTED = 1,
        MODE_REMOVED = 2,
        MODE_MOUNT = 3,
        MODE_CHECK = 4,
        MODE_OPEN = 5,
        MODE_GET_STATUS = 6,
        MODE_FORMAT = 7,
        MODE_CREATE = 8,
        MODE_DELETE = 9,
        MODE_READ = 10,
        MODE_WRITE = 11,
        MODE_FREE_BLOCKS = 12,
        MODE_SET_STATUS = 13,
        MODE_EXIST_NUM = 14
    };

    /* Request kinds passed to StartRequest (names inferred from the Req_* methods). */
    enum RequestKind {
        REQ_NONE = 0,
        REQ_FORMAT = 1,
        REQ_CREATE = 2,
        REQ_DELETE = 3,
        REQ_READ = 4,
        REQ_WRITE = 5,
        REQ_FREE_BLOCKS = 6,
        REQ_EXIST_NUM = 7
    };

    /* Operation results returned by GetResult() (inferred enum and enumerator names from
     * HandleCardError, CheckDriveRemoved, ExecCheck, ExecGetStatus and ExecCreate). RESULT_OK,
     * RESULT_ERROR, RESULT_NO_CARD and RESULT_WRONG_DEVICE are also used for m_driveErr. Value 11
     * is TMemoryCardCtrl::RESULT_ID_MISMATCH (set only by TMemoryCardCtrl). */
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
        RESULT_WRONG_ENCODING = 12
    };

    /* Bits of m_openFlags (names inferred from ExecMount, StartOpen, ExecOpen, StartGetStatus,
     * ExecGetStatus, ExecCreate, EndRequestSuccess, EndRequestError and ~TMemoryCardDrive). */
    enum OpenFlag { OPEN_FLAG_MOUNTED = 1, OPEN_FLAG_FILE_OPEN = 2, OPEN_FLAG_STATUS_VALID = 4 };

    /* Allocates the object for card channel 0 or 1 and returns it, or null for another channel
     * or when the allocation fails. */
    static TMemoryCardDrive *Create(int channel);
    /* Clamps channel to 0 or 1. */
    TMemoryCardDrive(int channel);
    /* Unmounts the card and closes the file when they are open, then frees the work area. */
    ~TMemoryCardDrive();

    /* Copies the 2-byte company code and the 4-byte game code that the file must carry. */
    void SetGameCode(const char *company, const char *game);
    /* Advances the running operation; called once per frame. Returns m_status, which is set while
     * a request runs. */
    int Exec();
    /* Starts a request through StartRequest. Each returns whether the request started. Req_Write
     * does not read its header argument. */
    bool Req_FreeBlocks();
    bool Req_ExistNum(const char *name);
    bool Req_Write(const char *name, int size, void *buffer, TMemoryCardHeader *header);
    bool Req_Read(const char *name, int size, void *buffer);
    bool Req_Delete(const char *name);
    bool Req_Create(const char *name, int size, void *buffer, TMemoryCardHeader *header);
    bool Req_Format();
    /* Returns whether the card has at least size free bytes and a free file entry. */
    bool DriveInfo_CheckFree(int size) const;
    /* Returns the number of the game's files the last listing found. */
    int GetResultNum() const;
    /* Returns the result of the last operation (m_result, Result values; RESULT_OK on success). */
    int GetResult() const;
    /* Returns whether an operation is running (m_status). */
    int GetStatus() const;
    /* Returns the card state from the last probe (m_driveErr): RESULT_OK when a card is present,
     * RESULT_NO_CARD when there is none, RESULT_WRONG_DEVICE for another device and RESULT_ERROR
     * otherwise. */
    int GetDriveErr() const;

  private:
    /* Probes the card until the SDK is no longer busy and returns the result. Matching workaround:
     * an inferred inline member (name inferred), of which no copy is known (the other consoles'
     * releases do not have this code). The twelve start functions begin with these statements, and
     * all of them stay calls in StartMode (USA (GUPE8P) 0x8029B7C8 to 0x8029B84C), down to the
     * 0x48 bytes of StartExistNum, which the compiler does to functions of that size only when
     * they contain a call that could be expanded as well. Revisit when a release with a copy turns
     * up. */
    s32 Probe() {
        s32 result;
        s32 memSize;
        s32 sectorSize;

        do {
            result = CARDProbeEx(m_channel, &memSize, &sectorSize);
        } while (result == CARD_RESULT_BUSY);
        return result;
    }
    /* MODE_EXIST_NUM exec: reads the status of each directory entry and counts the files with the
     * game's company and game codes whose names contain the requested name. */
    void ExecExistNum();
    /* MODE_EXIST_NUM start. */
    bool StartExistNum();
    /* MODE_SET_STATUS exec. */
    void ExecSetStatus();
    /* MODE_SET_STATUS start: writes the file status. */
    bool StartSetStatus();
    /* MODE_FREE_BLOCKS exec: stores the free bytes and file entries. */
    void ExecFreeBlocks();
    /* MODE_FREE_BLOCKS start. */
    bool StartFreeBlocks();
    /* MODE_WRITE exec: after creating the file, fills its status from the header and goes to
     * MODE_SET_STATUS. */
    void ExecWrite();
    /* MODE_WRITE start: writes the buffer to the file. */
    bool StartWrite();
    /* MODE_READ exec. */
    void ExecRead();
    /* MODE_READ start: reads the file into the buffer. */
    bool StartRead();
    /* MODE_DELETE exec. */
    void ExecDelete();
    /* MODE_DELETE start: deletes the file. */
    bool StartDelete();
    /* MODE_CREATE exec: goes on to MODE_GET_STATUS with the new file open. */
    void ExecCreate();
    /* MODE_CREATE start: creates the file. */
    bool StartCreate();
    /* MODE_FORMAT exec. */
    void ExecFormat();
    /* MODE_FORMAT start: formats the card. */
    bool StartFormat();
    /* MODE_GET_STATUS exec: goes on to MODE_READ or MODE_WRITE. */
    void ExecGetStatus();
    /* MODE_GET_STATUS start: reads the file status. */
    bool StartGetStatus();
    /* MODE_OPEN exec: goes on to MODE_GET_STATUS. */
    void ExecOpen();
    /* MODE_OPEN start: opens the file. */
    bool StartOpen();
    /* MODE_CHECK exec: goes on to the mode of the request kind. */
    void ExecCheck();
    /* MODE_CHECK start: checks the card. */
    bool StartCheck();
    /* MODE_MOUNT exec: goes on to MODE_CHECK. */
    void ExecMount();
    /* MODE_MOUNT start: mounts the card. */
    bool StartMount();
    /* MODE_REMOVED, MODE_INSERTED and MODE_INIT_PROBE exec: probe the card and go to MODE_INSERTED
     * when a card is present (MODE_REMOVED) or to MODE_REMOVED when it is not (MODE_INSERTED);
     * MODE_INIT_PROBE does either. */
    void ExecRemoved();
    void ExecInserted();
    void ExecInitProbe();
    /* Probes the card; when none is ready, ends the request with the card state as its result and
     * returns true. */
    bool CheckDriveRemoved();
    /* Ends the request with the result for the SDK error code cardResult. */
    void HandleCardError(s32 cardResult);
    /* Ends the request with failure (the result already stored) or success, unmounting the card
     * and closing the file, and goes to MODE_REMOVED or MODE_INSERTED. */
    void EndRequestError();
    void EndRequestSuccess();
    /* Starts mode; m_modeStarted records whether its start function succeeded. */
    void SetMode(int mode);
    /* Calls the exec or the start function of mode. */
    void ExecMode(int mode);
    bool StartMode(int mode);
    /* Starts a request of kind when none is running: MODE_MOUNT mounts the card first. */
    bool StartRequest(int kind);

    /* 0x00 */ TMemoryCardDriveWork *m_work;
    /* 0x04 */ s32 m_channel;
    /* 0x08 */ int m_driveErr;
    /* The current mode. */
    /* 0x0C */ int m_mode;
    /* Whether the current mode's start function has succeeded. */
    /* 0x10 */ int m_modeStarted;
    /* Whether a request is running. */
    /* 0x14 */ int m_status;
    /* The request kind. */
    /* 0x18 */ int m_requestKind;
    /* The request result. */
    /* 0x1C */ int m_result;
    /* OpenFlag bits. */
    /* 0x20 */ u32 m_openFlags;
    /* 0x24 */ int m_dataSize;
    /* 0x28 */ void *m_dataBuffer;
    /* 0x2C */ TMemoryCardHeader *m_header;
    /* 0x30 */ s32 m_freeBytes;
    /* 0x34 */ s32 m_freeFiles;
};
CHECK_SIZEOF(TMemoryCardDrive, 0x38);

#endif
