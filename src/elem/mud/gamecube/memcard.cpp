#line 2 "c:/ad/jack/src/elem/mud/gamecube/memcard.cpp"
// Memory cards: operations (probe, format, free space, find, create, read, write, verify, delete)
// that a worker thread runs one at a time, and the buffered file writer/reader with an MD5 of
// what goes through them (see memcard.h). slot, s_operation, mc::SLOT_A/SLOT_B and
// MAX_FILENAME_LENGTH are real (asserts); the other names are made up, apart from the SDK's.
#include "elem/macros.h"
#include <new>
#include <string.h>
#include <vector>
#include "elem/bent/debug.h"
#include "elem/bent/scratch.h"
#include "elem/bent/md5.h"
#include "elem/twig/restype.h"
#include "elem/mud/gamecube/memcard.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);

// The CARD and OS libraries (declared here: the SDK headers are MWCC-only)
struct CARDFileInfo {
    /* 0x00 */ long chan;
    /* 0x04 */ long fileNo;
    /* 0x08 */ long offset;
    /* 0x0C */ long length;
    /* 0x10 */ unsigned short iBlock;
};

struct CARDStat {
    /* 0x00 */ char fileName[32];
    /* 0x20 */ unsigned long length;
    /* 0x24 */ unsigned long time;
    /* 0x28 */ unsigned char gameName[4];
    /* 0x2C */ unsigned char company[2];
    /* 0x2E */ unsigned char bannerFormat;
    /* 0x2F */ unsigned char unk2F;
    /* 0x30 */ unsigned long iconAddr;
    /* 0x34 */ unsigned short iconFormat;
    /* 0x36 */ unsigned short iconSpeed;
    /* 0x38 */ unsigned long commentAddr;
    /* 0x3C */ char unk3C[0x30];
};

struct OSThread {
    /* 0x00 */ char unk0[0x318];
};
struct OSMutex {
    /* 0x00 */ char unk0[0x18];
};
struct OSCond {
    /* 0x00 */ char unk0[0x8];
};
struct OSSemaphore {
    /* 0x00 */ char unk0[0x10];
};
struct OSAlarm {
    /* 0x00 */ char unk0[0x30];
};

extern "C" {
long CARDProbeEx(long chan, long* memSize, long* sectorSize);
long CARDMount(long chan, void* work, void (*detach)(long chan, long result));
long CARDUnmount(long chan);
long CARDGetStatus(long chan, long fileNo, CARDStat* stat);
long CARDSetStatus(long chan, long fileNo, CARDStat* stat);
long CARDOpen(long chan, const char* name, CARDFileInfo* file);
long CARDCreate(long chan, const char* name, unsigned long size, CARDFileInfo* file);
long CARDClose(CARDFileInfo* file);
long CARDRead(CARDFileInfo* file, void* buf, long length, long offset);
long CARDWrite(CARDFileInfo* file, const void* buf, long length, long offset);
long CARDDelete(long chan, const char* name);
long CARDFormat(long chan);
long CARDCheck(long chan);
long CARDFreeBlocks(long chan, long* bytes, long* files);
void CARDInit();
long long OSGetTime();
void OSInitMutex(OSMutex* mutex);
void OSLockMutex(OSMutex* mutex);
void OSUnlockMutex(OSMutex* mutex);
void OSInitCond(OSCond* cond);
void OSWaitCond(OSCond* cond, OSMutex* mutex);
void OSSignalCond(OSCond* cond);
void OSInitSemaphore(OSSemaphore* sem, long count);
long OSWaitSemaphore(OSSemaphore* sem);
long OSSignalSemaphore(OSSemaphore* sem);
void OSCreateAlarm(OSAlarm* alarm);
void OSSetAlarm(OSAlarm* alarm, long long tick, void (*handler)(OSAlarm* alarm, void* context));
int OSCreateThread(OSThread* thread, void* (*func)(void*), void* param, void* stack, unsigned long size, long prio,
                   unsigned short attr);
long OSResumeThread(OSThread* thread);
unsigned long roundUp(unsigned long value, unsigned long align);  // elem/mud/ResourceFile.cpp
}

struct OSGlobals {
    /* 0x00 */ char mUnused[0xF8];
    /* 0xF8 */ unsigned long mBusClock;
};

void waitForFrame();

#define MAX_FILENAME_LENGTH 31

// A save's header
struct SaveHeader {
    /* 0x00 */ unsigned long mDataSize;
    /* 0x04 */ unsigned long mDataOffset;  // where it is
    /* 0x08 */ unsigned long mExtraSize;  // the size of the second data
    /* 0x0C */ unsigned long mExtraOffset;  // where it is
    /* 0x10 */ CardFileName mNames[2];
};

// Writes a file through a buffer
struct CardWriter {
    CardWriter(CARDFileInfo* f, char* buf, unsigned long size);
    long tell() const;
    void align(long align);
    void write(const void* p, unsigned long n);
    void resetDigest();
    void getDigest(unsigned char* digest);
    void flush();

    /* 0x00 */ CARDFileInfo* mFile;
    /* 0x04 */ char* mBuffer;
    /* 0x08 */ char* mBufferEnd;
    /* 0x0C */ char* mCursor;
    /* 0x10 */ long mOffset;  // the buffer's offset in the file
    /* 0x14 */ MD5Context mDigest;
    /* 0x6C */ int mResult;  // 11 until something fails
};

// Reads a file through a buffer
struct CardReader {
    CardReader(CARDFileInfo* f, unsigned long size, char* buf, unsigned long bufSize);
    void read(void* p, unsigned long n);
    void seek(long offset);
    void getDigest(unsigned char* digest);

    /* 0x00 */ CARDFileInfo* mFile;
    /* 0x04 */ unsigned long mFileSize;
    /* 0x08 */ char* mBuffer;
    /* 0x0C */ char* mBufferEnd;
    /* 0x10 */ char* mCursor;
    /* 0x14 */ long mOffset;  // the buffer's offset in the file
    /* 0x18 */ MD5Context mDigest;
    /* 0x70 */ int mResult;  // 11 until something fails
};

// An operation
class CardOperation {
public:
    virtual int run() = 0;
    void start();

    /* 0x00 */ mc::Slot slot;  // real (assert)
    /* 0x04 vtable */
};

// Probes the slot
class ProbeOperation : public CardOperation {
public:
    virtual int run();
    /* 0x08 */ int* mOut;
};

// Mounts the card around runMounted
class MountedOperation : public CardOperation {
public:
    virtual int run();
    virtual int runMounted() = 0;
};

class FormatOperation : public MountedOperation {
public:
    virtual int runMounted();  // formats
};

// Checks the card around runChecked
class CheckedOperation : public MountedOperation {
public:
    virtual int runMounted();
    virtual int runChecked() = 0;
};

class FreeBlocksOperation : public CheckedOperation {
public:
    virtual int runChecked();  // free blocks
    /* 0x08 */ int* mOut;
};

class RoomOperation : public CheckedOperation {
public:
    virtual int runChecked();  // room for files
    /* 0x08 */ int mFiles;
    /* 0x0C */ long mBytes;
    /* 0x10 */ int* mOut;
};

class FindOperation : public CheckedOperation {
public:
    virtual int runChecked();  // finds files
    /* 0x08 */ CardFileName mPattern;
    /* 0x28 */ std::vector<CardFileName>* mOut;
};

class NewNameOperation : public CheckedOperation {
public:
    virtual int runChecked();  // creates a name no file has
    /* 0x08 */ CardFileName mPrefix;
    /* 0x28 */ CardFileName* mOut;
};

class ReadInfoOperation : public CheckedOperation {
public:
    virtual int runChecked();  // reads a header
    /* 0x08 */ CardFileName mFileName;
    /* 0x28 */ SaveInfo* mOut;
};

class WriteOperation : public CheckedOperation {
public:
    virtual int runChecked();  // writes a save
    /* 0x08 */ CardFileName mFileName;
    /* 0x28 */ SaveDesc mSave;
};

class ReadOperation : public CheckedOperation {
public:
    virtual int runChecked();  // reads a save and checks it
    /* 0x08 */ CardFileName mFileName;
    /* 0x28 */ void* mBuffer;
    /* 0x2C */ unsigned long mSize;
    /* 0x30 */ int mExtra;  // the second data
};

class DeleteOperation : public CheckedOperation {
public:
    virtual int runChecked();  // deletes
    /* 0x08 */ CardFileName mFileName;
};

static char s_cardWorkArea[0xA000];  // the CARD library's work area
static char s_fileBuffer[0x2000];
static OSThread s_thread;
static OSMutex s_mutex;
static OSSemaphore s_probeSemaphore;
static OSAlarm s_probeAlarm;
static OSCond s_operationReady;
int s_initialized = 0;
// Shared with the card thread: volatile (the stores keep their source order on both sides)
CardOperation* volatile s_operation = 0;
volatile int s_result = 0;  // the last result
volatile float s_progress = 0.0f;

static void probeAlarm(OSAlarm* alarm, void* context);
static void cardDetached(long chan, long result);

// 0x8014C808
int ProbeOperation::run()
{
    long mem;
    long sector;
    for (;;) {
        switch (CARDProbeEx(slot, &mem, &sector)) {
        case -3:
            *mOut = 1;
            return 11;
        case -2:
            *mOut = 2;
            return 11;
        case 0:
            if (sector == 0x2000) {
                *mOut = 3;
            } else {
                *mOut = 2;
            }
            return 11;
        case -1:
            OSSetAlarm(&s_probeAlarm, (((OSGlobals*)0x80000000)->mBusClock / 4000) * 16, probeAlarm);
            OSWaitSemaphore(&s_probeSemaphore);
            break;
        default:
            return 12;
        }
    }
}

// 0x8014C910
int MountedOperation::run()
{
    ELEM_ASSERT(267, (slot==mc::SLOT_A)||(slot==mc::SLOT_B));
    int result;
    switch (CARDMount(slot, s_cardWorkArea, cardDetached)) {
    case -3:
    case -2:
        return 1;
    case -5:
        return 2;
    case 0:
    case -6:
    case -13:
        result = runMounted();
        CARDUnmount(slot);
        return result;
    default:
        return 12;
    }
}

// 0x8014F09C
// Whether the name matches the pattern (? and *)
static int matchesPattern(const char* name, const char* pattern)
{
    for (;;) {
        char wanted = *pattern++;
        switch (wanted) {
        case 0:
            return *name == 0;
        case '?':
            //! @bug: '?' also matches the end of the name, so "save?" matches "save"
            if (*name) {
                name++;
            }
            break;
        case '*':
            do {
                if (matchesPattern(name, pattern)) {
                    return 1;
                }
            } while (*name++);
            return 0;
        default:
            if (*name++ != wanted) {
                return 0;
            }
            break;
        }
    }
}

// 0x8014CA14
int FindOperation::runChecked()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 26 of 186 instructions differ
    // (ours has 1 fewer), starting before the call to CARDGetStatus.
    for (int i = 0; i < 127; i++) {
        CARDStat stat;
        switch (CARDGetStatus(slot, i, &stat)) {
        case 0:
            if (matchesPattern(stat.fileName, mPattern.mText)) {
                mOut->push_back(CardFileName(stat.fileName));
            }
            break;
        case -4:
        case -10:
            break;
        default:
            return 12;
        }
    }
    return 11;
}

// The MD5 of an index and the time
static inline void nameDigest(int index, unsigned char* digest)
{
    MD5Context context;
    md5Init(&context);
    md5Update(&context, &index, 4);
    long long time = OSGetTime();
    md5Update(&context, &time, 8);
    md5Final(&context, digest);
}

// 0x8014CCFC
// A file name: the prefix, then characters made from an MD5 of the index and the time
void makeFileName(const char* prefix, int index, char* out)
{
    // NON-MATCHING: the code matches, but the original isn't inlinable (it is called, not inlined,
    // in NewNameOperation::runChecked); ours is 72 insns, under the limit of 88
    unsigned char digest[16];
    nameDigest(index, digest);
    if (prefix) {
        strlcpy(out, prefix, 0x20);
    } else {
        *out = 0;
    }
    int len = strlen(out);
    int count = 0x1F - len;
    if (count > 0x10) {
        count = 0x10;
    }
    for (int i = 0; i < count; i++) {
        int letter = digest[i] % 92 + 0x20;
        if (letter == '*') {
            letter = '~';
        } else if (letter == '/') {
            letter = '}';
        } else if (letter == '?') {
            letter = '|';
        }
        out[len + i] = letter;
    }
    out[len + count] = 0;
}

// 0x8014CE30
int NewNameOperation::runChecked()
{
    // NON-MATCHING: largely different code; the original calls makeFileName where ours inlines it;
    // ours calls OSGetTime, md5Update, md5Final where the original inlines it; the original's
    // stack frame is 0x68 bytes smaller; an if/else is laid out the other way round; 99 of 124
    // instructions differ (ours has 56 more), starting before the call to makeFileName.
    for (int i = 0; i < 10; i++) {
        CardFileName name;
        makeFileName(mPrefix.mText, i, name.mText);
        CARDFileInfo file;
        long result = CARDOpen(slot, name.mText, &file);
        if (result == -3) {
            return 1;
        }
        if (result == -4) {
            *mOut = name;
            return 11;
        }
        if (result != 0) {
            return 12;
        }
        CARDClose(&file);
    }
    return 5;
}

// 0x8014CF40
int ReadInfoOperation::runChecked()
{
    CARDFileInfo file;
    long result = CARDOpen(slot, mFileName.mText, &file);
    switch (result) {
    case -4:
        return 5;
    case -6:
        return 2;
    case -3:
        return 1;
    case 0:
        break;
    default:
        return 12;
    }
    result = CARDRead(&file, s_fileBuffer, 0x200, 0);
    if (result == -3) {
        CARDClose(&file);
        return 1;
    }
    if (result == 0) {
        const SaveHeader* header = (const SaveHeader*)s_fileBuffer;
        mOut->mDataSize = header->mDataSize;
        mOut->mExtraSize = header->mExtraSize;
        mOut->mGameName = header->mNames[0];
        mOut->mComment = header->mNames[1];
        result = CARDClose(&file);
        if (result == -3) {
            return 1;
        }
        if (result == 0) {
            return 11;
        }
        return 12;
    }
    return 12;
}

// Whether a texture can be a banner or an icon of that size
static inline int isPictureOf(const SaveTexture* texture, unsigned long size)
{
    if (texture && 3 == texture->mFormat && *((const char*)texture + texture->mPalette + 0x16) == 1 && texture->mSize == size) {
        return 1;
    }
    return 0;
}

// 0x8014D0E8
// The size of a save's file, and where its data go
static int getSaveLayout(const SaveDesc* desc, unsigned long* off1, unsigned long* off2)
{
    // NON-MATCHING: an if/else is laid out the other way round; 43 of 84 instructions differ (ours
    // has 12 more), starting before the call to roundUp.
    unsigned long size = 0x50;
    const SavePictures& pic = desc->mPictures;
    if (isPictureOf(pic.mBanner, 0x600020)) {
        size = 0xE50;
    }
    if (isPictureOf(pic.mIcon, 0x200020)) {
        long frames = pic.mIcon->mFrames;
        if (frames > 8) {
            frames = 8;
        }
        size += 0x200 + frames * 0x400;
    }
    size = roundUp(size, 0x200);
    if (off1) {
        *off1 = size;
    }
    size = roundUp(desc->mDataSize + size + 0x10, 0x200);
    if (off2) {
        *off2 = size;
    }
    return roundUp(desc->mExtraSize + size + 0x10, 0x2000);
}

// 0x8014F164
CardWriter::CardWriter(CARDFileInfo* file, char* buf, unsigned long size) : mFile(file), mBuffer(buf), mBufferEnd(mBuffer + size), mCursor(mBuffer), mOffset(0)
{
    md5Init(&mDigest);
    mResult = 11;
}

// 0x8014F1BC
long CardWriter::tell() const
{
    return mCursor + mOffset - mBuffer;
}

// 0x8014F1D4
void CardWriter::align(long align)
{
    if (align >= mBufferEnd - mBuffer) {
        flush();
        mOffset = (mOffset + align - 1) & -align;
    } else {
        long used = mCursor - mBuffer;
        long aligned = (used + align - 1) & -align;
        for (; used < aligned; used++) {
            *mCursor++ = 0;
        }
    }
}

// 0x8014F27C
void CardWriter::write(const void* data, unsigned long size)
{
    md5Update(&mDigest, data, size);
    while (size) {
        unsigned long avail = mBufferEnd - mCursor;
        if (avail) {
            unsigned long chunk = avail;
            if ((long)chunk > (long)size) {
                chunk = size;
            }
            memcpy(mCursor, data, chunk);
            data = (const char*)data + chunk;
            size -= chunk;
            mCursor += chunk;
        } else {
            flush();
        }
    }
}

// 0x8014F30C
void CardWriter::resetDigest()
{
    md5Init(&mDigest);
}

// 0x8014F330
void CardWriter::getDigest(unsigned char* digest)
{
    md5Final(&mDigest, digest);
}

// 0x8014F354
void CardWriter::flush()
{
    if (mResult == 11) {
        switch (CARDWrite(mFile, mBuffer, mBufferEnd - mBuffer, mOffset)) {
        case -3:
            mResult = 1;
            break;
        case -5:
            mResult = 2;
            break;
        case 0:
            break;
        default:
            mResult = 12;
            break;
        }
    }
    mCursor = mBuffer;
    mOffset += mBufferEnd - mBuffer;
}

static inline const void* relativeOrNull(const int* ptr)
{
    return 1 == (*ptr) ? 0 : (const char*)ptr + *ptr;
}

// 0x8014D208
// Writes a save's banner and icons, and fills in their part of its status
static void writeBannerAndIcons(const SavePictures* pic, CardWriter* writer, CARDStat* stat)
{
    // NON-MATCHING: an if/else is laid out the other way round; 122 of 297 instructions differ
    // (ours has 1 fewer), starting before the call to md5Update.
    stat->iconAddr = writer->tell();
    const SaveTexture* banner = pic->mBanner;
    if (banner) {
        if (!isPictureOf(banner, 0x600020)) {
            stat->bannerFormat &= ~3;
        } else {
            stat->bannerFormat = (stat->bannerFormat & ~3) | 1;
            writer->write(relativeOrNull(&banner->mPixels[0]), 0xC00);
            writer->write(relativeOrNull((const int*)((const char*)&banner->mPalette + banner->mPalette)), 0x200);
        }
    }
    const SaveTexture* icon = pic->mIcon;
    if (!isPictureOf(icon, 0x200020)) {
        for (int i = 0; i < 8; i++) {
            short mask = ~(3 << (i << 1));
            stat->iconFormat &= mask;
            stat->iconSpeed &= mask;
        }
    } else {
        long frames = icon->mFrames;
        if (frames > 8) {
            frames = 8;
        }
        int i;
        for (i = 0; i < (int)frames; i++) {
            switch (pic->mIconSpeeds[i]) {
            case 2:
                stat->iconSpeed = (stat->iconSpeed & ~(3 << i * 2)) | (1 << i * 2);
                break;
            case 1:
                stat->iconSpeed = (stat->iconSpeed & ~(3 << i * 2)) | (2 << i * 2);
                break;
            default:
                stat->iconSpeed |= 3 << i * 2;
                break;
            }
            stat->iconFormat = (1 << i * 2) | (stat->iconFormat & ~(3 << i * 2));
            writer->write(relativeOrNull(&icon->mPixels[i * icon->unkA * icon->mMipLevels]), 0x400);
        }
        for (; i < 8; i++) {
            stat->iconSpeed &= ~(3 << i * 2);
            stat->iconFormat &= ~(3 << i * 2);
        }
        writer->write(relativeOrNull((const int*)((const char*)&icon->mPalette + icon->mPalette)), 0x200);
    }
    if (pic->mIconBounces) {
        stat->bannerFormat |= 4;
    } else {
        stat->bannerFormat &= ~4;
    }
}

// 0x8014D6AC
int WriteOperation::runChecked()
{
    // NON-MATCHING: an if/else is laid out the other way round; 46 of 427 instructions differ (ours
    // has 1 more), starting before the call to md5Init.
    unsigned long off1;
    unsigned long off2;
    unsigned long size = getSaveLayout(&mSave, &off1, &off2);
    CARDFileInfo file;
    long result = CARDOpen(slot, mFileName.mText, &file);
    switch (result) {
    case -3:
        return 1;
    case -4:
        result = CARDCreate(slot, mFileName.mText, size, &file);
        switch (result) {
        case -5:
            return 2;
        case -3:
            return 1;
        case -9:
        case -8:
            return 6;
        case 0:
            break;
        default:
            return 12;
        }
        break;
    case 0:
        break;
    default:
        return 12;
    }
    CARDStat stat;
    result = CARDGetStatus(slot, file.fileNo, &stat);
    if (result == -3) {
        CARDClose(&file);
        return 1;
    }
    if (result != 0) {
        CARDClose(&file);
        return 12;
    }
    if (stat.length < size) {
        CARDClose(&file);
        return 6;
    }
    CardWriter writer(&file, s_fileBuffer, sizeof(s_fileBuffer));
    SaveHeader header;
    header.mDataSize = mSave.mDataSize;
    header.mDataOffset = off1;
    header.mExtraSize = mSave.mExtraSize;
    header.mExtraOffset = off2;
    header.mNames[0] = mSave.mGameName;
    header.mNames[1] = mSave.mComment;
    writer.write(&header, sizeof(header));
    writeBannerAndIcons(&mSave.mPictures, &writer, &stat);
    writer.align(0x200);
    unsigned char digest[16];
    writer.resetDigest();
    writer.write(mSave.mData, mSave.mDataSize);
    writer.getDigest(digest);
    writer.write(digest, sizeof(digest));
    writer.align(0x200);
    writer.resetDigest();
    if (mSave.mExtraSize) {
        writer.write(mSave.mExtraData, mSave.mExtraSize);
    }
    writer.getDigest(digest);
    writer.write(digest, sizeof(digest));
    writer.flush();
    if (writer.mResult != 11) {
        CARDClose(&file);
        return writer.mResult;
    }
    stat.commentAddr = 0x10;
    result = CARDSetStatus(slot, file.fileNo, &stat);
    if (result == -3) {
        CARDClose(&file);
        return 1;
    }
    if (result == -5) {
        CARDClose(&file);
        return 2;
    }
    if (result != 0) {
        CARDClose(&file);
        return 12;
    }
    result = CARDClose(&file);
    if (result == -3) {
        return 1;
    }
    if (result != 0) {
        return 12;
    }
    return writer.mResult;
}

// 0x8014F3F8
CardReader::CardReader(CARDFileInfo* file, unsigned long size, char* buf, unsigned long bufSize) : mFile(file), mFileSize(size), mBuffer(buf), mBufferEnd(mBuffer + bufSize), mCursor(mBufferEnd), mOffset(0)
{
    md5Init(&mDigest);
    mResult = 11;
}

// 0x8014F454
void CardReader::seek(long offset)
{
    mOffset = offset;
    mCursor = mBufferEnd;
    md5Init(&mDigest);
}

// 0x8014F488
void CardReader::getDigest(unsigned char* digest)
{
    md5Final(&mDigest, digest);
}

// 0x8014DD54
void CardReader::read(void* out, unsigned long size)
{
    // The copy of out is the one insn that keeps this out of line (91 insns, the limit is 88 after
    // the three parameter copies): the original isn't inlinable
    void* dst = out;
    while (size) {
        long avail = mBufferEnd - mCursor;
        if (avail) {
            long chunk = avail;
            if (chunk > (long)size) {
                chunk = size;
            }
            md5Update(&mDigest, mCursor, chunk);
            if (dst) {
                memcpy(dst, mCursor, chunk);
                dst = (char*)dst + chunk;
            }
            size -= chunk;
            mCursor += chunk;
        } else {
            if (mResult == 11) {
                long len = mBufferEnd - mBuffer;
                if (len > (long)(mFileSize - mOffset)) {
                    len = mFileSize - mOffset;
                }
                int error;
                switch (CARDRead(mFile, mBuffer, len, mOffset)) {
                case -3:
                    error = 1;
                    break;
                case -11:
                    error = 6;
                    break;
                case 0:
                    goto done;
                default:
                    error = 12;
                    break;
                }
                mResult = error;
            done:;
            }
            mCursor = mBuffer;
            mOffset += mBufferEnd - mBuffer;
        }
    }
}

// 0x8014DE78
int ReadOperation::runChecked()
{
    // NON-MATCHING: the original has `lwz r0, 0x100(r1)` where ours has `lwz r3, 0x100(r1)`; the
    // original has an extra `mr r3, r0` near the call to digestsEqual.
    CARDFileInfo file;
    switch (CARDOpen(slot, mFileName.mText, &file)) {
    case -4:
        return 5;
    case -6:
        return 2;
    case -3:
        return 1;
    case 0:
        break;
    default:
        return 12;
    }
    CARDStat stat;
    long result = CARDGetStatus(slot, file.fileNo, &stat);
    if (result == -3) {
        CARDClose(&file);
        return 1;
    }
    if (result != 0) {
        CARDClose(&file);
        return 12;
    }
    CardReader reader(&file, stat.length, s_fileBuffer, sizeof(s_fileBuffer));
    SaveHeader header;
    reader.read(&header, sizeof(header));
    if (mSize != (mExtra ? header.mExtraSize : header.mDataSize)) {
        CARDClose(&file);
        return 9;
    }
    reader.seek(mExtra ? header.mExtraOffset : header.mDataOffset);
    reader.read(mBuffer, mSize);
    unsigned char digest[16];
    unsigned char stored[16];
    reader.getDigest(digest);
    reader.read(stored, sizeof(stored));
    long closed = CARDClose(&file);
    if (closed == -3) {
        return 1;
    }
    if (closed != 0) {
        return 12;
    }
    if (reader.mResult != 11) {
        return reader.mResult;
    }
    return digestsEqual(digest, stored) == 1 ? 11 : 8;
}

void* cardThread(void* param);

// 0x8014E084
void CardOperation::start()
{
    ELEM_ASSERT(1154, (slot==mc::SLOT_A)||(slot==mc::SLOT_B));
    if (!s_initialized) {
        CARDInit();
        s_initialized = 1;
        OSInitMutex(&s_mutex);
        OSInitCond(&s_operationReady);
        OSInitSemaphore(&s_probeSemaphore, 0);
        OSCreateAlarm(&s_probeAlarm);
        char* stack = new char[0x1000];
        OSCreateThread(&s_thread, cardThread, 0, stack + 0x1000, 0x1000, 0x10, 1);
        OSResumeThread(&s_thread);
    }
    OSLockMutex(&s_mutex);
    s_operation = this;
    s_result = 0;
    s_progress = 0.0f;
    OSSignalCond(&s_operationReady);
    OSUnlockMutex(&s_mutex);
}

// 0x8014E1A8
void checkRoom(mc::Slot slot, int count, const SaveDesc* saves, int* out)
{
    ELEM_ASSERT(1208, s_operation == __null);
    ELEM_ASSERT(1209, slot == mc::SLOT_A || slot == mc::SLOT_B);
    static RoomOperation operation;
    operation.mBytes = 0;
    operation.slot = slot;
    operation.mFiles = count;
    for (int i = 0; i < count; i++) {
        operation.mBytes += getSaveLayout(&saves[i], 0, 0);
    }
    operation.mOut = out;
    operation.start();
}

void findFiles(mc::Slot slot, const char* pattern, std::vector<CardFileName>* out)
{
    ELEM_ASSERT(1224, s_operation == __null);
    ELEM_ASSERT(1225, slot == mc::SLOT_A || slot == mc::SLOT_B);
    ELEM_ASSERT(1226, (int)strlen(pattern) <= MAX_FILENAME_LENGTH);
    static FindOperation operation;
    operation.slot = slot;
    operation.mPattern.set(pattern);
    operation.mOut = out;
    operation.start();
}

// 0x8014E464
void makeNewFileName(mc::Slot slot, const char* prefix, CardFileName* out)
{
    ELEM_ASSERT(1238, s_operation == __null);
    ELEM_ASSERT(1239, slot == mc::SLOT_A || slot == mc::SLOT_B);
    ELEM_ASSERT(1240, (int)strlen(prefix) <= MAX_FILENAME_LENGTH);
    static NewNameOperation operation;
    operation.slot = slot;
    operation.mPrefix.set(prefix);
    operation.mOut = out;
    operation.start();
}

// 0x8014E5D4
void readSaveInfo(mc::Slot slot, const char* filename, SaveInfo* out)
{
    ELEM_ASSERT(1255, s_operation == __null);
    ELEM_ASSERT(1256, slot == mc::SLOT_A || slot == mc::SLOT_B);
    ELEM_ASSERT(1257, (int)strlen(filename) <= MAX_FILENAME_LENGTH);
    static ReadInfoOperation operation;
    operation.slot = slot;
    operation.mFileName.set(filename);
    operation.mOut = out;
    operation.start();
}

// 0x8014E744
void writeSave(mc::Slot slot, const char* filename, const SaveDesc* save)
{
    ELEM_ASSERT(1270, s_operation == __null);
    ELEM_ASSERT(1271, slot == mc::SLOT_A || slot == mc::SLOT_B);
    ELEM_ASSERT(1272, (int)strlen(filename) <= MAX_FILENAME_LENGTH);
    static WriteOperation operation;
    operation.slot = slot;
    operation.mFileName.set(filename);
    operation.mSave = *save;
    operation.start();
}

// 0x8014E910
void readSave(mc::Slot slot, const char* filename, void* buf, unsigned long size, int extra)
{
    ELEM_ASSERT(1284, s_operation == __null);
    ELEM_ASSERT(1285, slot == mc::SLOT_A || slot == mc::SLOT_B);
    ELEM_ASSERT(1286, (int)strlen(filename) <= MAX_FILENAME_LENGTH);
    static ReadOperation operation;
    operation.slot = slot;
    operation.mFileName.set(filename);
    operation.mBuffer = buf;
    operation.mSize = size;
    operation.mExtra = extra;
    operation.start();
}

// 0x8014EA94
void deleteSave(mc::Slot slot, const char* filename)
{
    ELEM_ASSERT(1300, s_operation == __null);
    ELEM_ASSERT(1301, slot == mc::SLOT_A || slot == mc::SLOT_B);
    ELEM_ASSERT(1302, (int)strlen(filename) <= MAX_FILENAME_LENGTH);
    static DeleteOperation operation;
    operation.slot = slot;
    operation.mFileName.set(filename);
    operation.start();
}

// 0x8014EE58
// The alarm: the probe can go on
static void probeAlarm(OSAlarm* alarm, void* context)
{
    OSSignalSemaphore(&s_probeSemaphore);
}

// 0x8014EE80
// The card was taken out
static void cardDetached(long chan, long result)
{
}

// 0x8014EE84
int FormatOperation::runMounted()
{
    switch (CARDFormat(slot)) {
    case -3:
        return 1;
    case -5:
        return 2;
    case 0:
        return 11;
    default:
        return 12;
    }
}

// 0x8014EEE8
int CheckedOperation::runMounted()
{
    switch (CARDCheck(slot)) {
    case -3:
        return 1;
    case -5:
        return 2;
    case -6:
        return 3;
    case -13:
        return 4;
    case 0:
        return runChecked();
    default:
        return 12;
    }
}

// 0x8014EF8C
int FreeBlocksOperation::runChecked()
{
    long bytes;
    long files;
    switch (CARDFreeBlocks(slot, &bytes, &files)) {
    case -3:
        return 1;
    case 0:
        *mOut = bytes / 0x2000;
        return 11;
    default:
        return 12;
    }
}

// 0x8014F008
int RoomOperation::runChecked()
{
    long bytes;
    long files;
    switch (CARDFreeBlocks(slot, &bytes, &files)) {
    case -3:
        return 1;
    case 0:
        *mOut = mBytes <= bytes && mFiles <= files;
        return 11;
    default:
        return 12;
    }
}


// 0x8014F4AC
int DeleteOperation::runChecked()
{
    switch (CARDDelete(slot, mFileName.mText)) {
    case -3:
        return 1;
    case -4:
        return 5;
    case 0:
        return 11;
    case -5:
        return 2;
    default:
        return 12;
    }
}

// 0x8014F528
// The worker thread
void* cardThread(void* param)
{
    OSLockMutex(&s_mutex);
    for (;;) {
        while (!s_operation) {
            OSWaitCond(&s_operationReady, &s_mutex);
        }
        OSUnlockMutex(&s_mutex);
        int result = s_operation->run();
        OSLockMutex(&s_mutex);
        s_operation = 0;
        s_result = result;
        s_progress = 1.0f;
    }
}

// 0x8014F5B8
void probeCard(mc::Slot slot, int* out)
{
    ELEM_ASSERT(1170, s_operation == __null);
    ELEM_ASSERT(1171, slot == mc::SLOT_A || slot == mc::SLOT_B);
    static ProbeOperation operation;
    operation.slot = slot;
    operation.mOut = out;
    operation.start();
}

// 0x8014F6AC
void formatCard(mc::Slot slot)
{
    ELEM_ASSERT(1181, s_operation == __null);
    ELEM_ASSERT(1182, slot == mc::SLOT_A || slot == mc::SLOT_B);
    static FormatOperation operation;
    operation.slot = slot;
    operation.start();
}

// 0x8014F78C
void getFreeBlocks(mc::Slot slot, int* out)
{
    ELEM_ASSERT(1191, s_operation == __null);
    ELEM_ASSERT(1192, slot == mc::SLOT_A || slot == mc::SLOT_B);
    static FreeBlocksOperation operation;
    operation.slot = slot;
    operation.mOut = out;
    operation.start();
}

// 0x8014F880
// The blocks a save needs
int getSaveBlocks(const SaveDesc* save)
{
    return getSaveLayout(save, 0, 0) / 0x2000;
}

// 0x8014F8B8
int getOperationResult(float* progress)
{
    if (progress) {
        *progress = s_progress;
    }
    return s_result;
}

// 0x8014F8D0
// Waits for the operation to finish
int waitForOperation()
{
    OSLockMutex(&s_mutex);
    while (s_operation) {
        OSUnlockMutex(&s_mutex);
        waitForFrame();
        OSLockMutex(&s_mutex);
    }
    int result = s_result;
    OSUnlockMutex(&s_mutex);
    return result;
}

// 0x8014F944
SavePictures::SavePictures()
{
    mBanner = 0;
    mIcon = 0;
    mIconBounces = 1;
    for (int i = 7; i >= 0; i--) {
        mIconSpeeds[i] = 0;
    }
}

// 0x8014F978
SaveDesc::SaveDesc() : mData(0), mDataSize(0), mExtraData(0), mExtraSize(0)
{
}

// 0x8014F9F4
// A copy of ResourceFile.cpp's round-up
unsigned long alignUp(unsigned long value, unsigned long align)
{
    return (value + align - 1) & -align;
}

#include "elem/unk_static88.h"
