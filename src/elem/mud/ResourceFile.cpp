#line 2 "c:/ad/jack/src/elem/mud/ResourceFile.cpp"
// Resource files: they are loaded one at a time and asynchronously (header, data, audio, meta
// data), their pointers fixed up and their resources handed to the load hooks of their types.
// Real names: ResourceFile (the file's), ResourceLoadHook (an error message), nTypes and
// MAX_TYPES (assert); the rest are made up.
#include "elem/macros.h"
#include <new>
#include <string.h>
#include <algorithm>
#include "elem/bent/circular.h"
#include "elem/fixedstring.h"
#include "elem/bent/packablepool.h"
#include "elem/bent/memdebug.h"
#include "elem/bent/debug.h"
#include "elem/bent/gamecube/disk.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('i', 'n', 'd', 'x'), 4, 8);

// A block of audio memory (elem/aram.cpp has the struct)
struct AramBlock {
    /* 0x00 */ char unk0[0x14];
    /* 0x14 */ unsigned long mAddress;  // its ARAM address
};

// A resource type (elem/twig/Resource.cpp)
struct ResourceSpec {
    /* 0x0 */ unsigned long typecode;
    /* 0x4 */ int version;
    /* 0x8 */ int alignment;
};

AramBlock* allocAram();  // audio memory
void freeAramBlock(AramBlock* b);  // elem/mud/gamecube/streaming-lowlevel.cpp
void copyToAramAndWait(unsigned long dst, const void* src, unsigned long size);  // copies to audio memory
void checkReset();
int diskGetStatus();
void waitForFrame();
ResourceSpec* findResourceSpec(unsigned long tag);
extern "C" unsigned long roundUpUnsigned(unsigned long value, unsigned long align);  // rounds up
extern "C" int roundUp(int value, int align);

class ResourceFile;

// A disk callback to a member of a resource file, with the result
// Its members are a base's: the constructors store them before the vptr (the base's own vptr
// store is dead and it gets no vtable)
class ResultCallbackBase : public DiskCallback {
public:
    ResultCallbackBase(ResourceFile* file, void (ResourceFile::*method)(int)) : mFile(file), mMethod(method) {}

    // (0x00 DiskCallback, its vtable)
    /* 0x04 */ ResourceFile* mFile;
    /* 0x08 */ void (ResourceFile::*mMethod)(int);
};

class ResultCallback : public ResultCallbackBase {
public:
    // 0x8013B758
    ResultCallback(ResourceFile* file, void (ResourceFile::*method)(int)) : ResultCallbackBase(file, method) {}
    virtual void onDone(int result);
};

// The same without the result
class VoidCallback : public DiskCallback {
public:
    // 0x8013B730
    VoidCallback(ResourceFile* file, void (ResourceFile::*method)()) : mFile(file), mMethod(method) {}
    virtual void onDone(int result);

    // (0x00 DiskCallback, its vtable)
    /* 0x04 */ ResourceFile* mFile;
    /* 0x08 */ void (ResourceFile::*mMethod)();
};

// What a resource type takes up
struct TypeUsage {
    TypeUsage();

    /* 0x00 */ unsigned long mType;
    /* 0x04 */ int mCount;  // resources
    /* 0x08 */ int mSize;  // bytes
    /* 0x0C */ int mAuxCount;  // in the auxiliary (audio) section
    /* 0x10 */ int mAuxSize;
};

bool typeLess(const TypeUsage& usage, unsigned long type);

// What a resource file takes up
struct FileUsage {
    enum { MAX_TYPES = 24 };
    FileUsage();
    TypeUsage* getType(unsigned long type, int make);
    void add(const FileUsage& other);

    /* 0x00 */ int mDataSize;
    /* 0x04 */ int mAudioSize;
    /* 0x08 */ int mCount;  // resources
    /* 0x0C */ int mSize;
    /* 0x10 */ int mAuxCount;
    /* 0x14 */ int mAuxSize;
    /* 0x18 */ unsigned long nTypes;  // real (assert)
    /* 0x1C */ TypeUsage mTypes[MAX_TYPES];  // sorted by type
};

// A resource's fixups: a count and their self-relative offset
struct FileFixups {
    const unsigned long* offsets() const { return (const unsigned long*)((const char*)&mOffset + mOffset); }

    /* 0x00 */ int mCount;
    /* 0x04 */ int mOffset;
};

// A resource in the meta data
struct MetaResource {
    /* 0x00 */ unsigned long mType;
    /* 0x04 */ unsigned long mOffset;  // bit 0: in the auxiliary section
    /* 0x08 */ unsigned long mSize;
    /* 0x0C */ FileFixups mFixups;
};

// The meta data: a count and the self-relative offset of the resources
struct MetaData {
    MetaResource* begin() { return (MetaResource*)((char*)&mOffset + mOffset); }
    MetaResource* end() { return begin() + mCount; }

    /* 0x00 */ int mCount;
    /* 0x04 */ int mOffset;
};

// A type of resource in a file
struct ResourceFileType {
    /* 0x0 */ unsigned long mTag;
    /* 0x4 */ unsigned short mVersion;
    /* 0x6 */ unsigned short mAlignment;
};

// The header of a resource file
struct ResourceFileHeader {
    /* 0x00 */ unsigned long mMagic;  // 'res\n'
    /* 0x04 */ union {
        unsigned long mWord;  // checked as a whole (7.0, any architecture)
        struct {
            unsigned char mMajor;
            unsigned char mMinor;
            unsigned char mArch;  // 3: GameCube
            unsigned char unk3;
        } mParts;
    } mVersion;
    /* 0x08 */ int mDataOffset;
    /* 0x0C */ unsigned long mDataSize;
    /* 0x10 */ int mAudioOffset;  // offset of the audio data
    /* 0x14 */ unsigned long mAudioSize;
    /* 0x18 */ unsigned long mResourcesOffset;  // offset of the resources in the data area
    /* 0x1C */ int mMetaOffset;  // offset of the meta data
    /* 0x20 */ unsigned long mMetaSize;  // meta data size
    /* 0x24 */ unsigned long mTypeCount;  // types
    /* 0x28 */ ResourceFileType mTypes[1];  // mTypeCount of them
};

class ResourceFileBase {
public:
    // 0x8013B6EC
    virtual ~ResourceFileBase() {}

    /* 0x00 vtable */
};

static inline char* blockAddress(StagedObject* block, int offset)
{
    char* base = 0;
    if (block) {
        base = (char*)block->mData;
    }
    return base + offset;
}

// A place in a heap block (the block can move): the block and an offset into it
struct BlockPos {
    BlockPos() {}
    BlockPos(StagedObject* block, const char* ptr) : mBlock(block), mOffset(ptr - blockAddress(block, 0)) {}
    BlockPos(const BlockPos& other) : mBlock(other.mBlock), mOffset(other.mOffset) {}
    void clear()
    {
        mBlock = 0;
        mOffset = 0;
    }
    char* get() const
    {
        char* base = 0;
        if (mBlock) {
            base = (char*)mBlock->mData;
        }
        return base + mOffset;
    }

    /* 0x00 */ StagedObject* mBlock;  // 0: an absolute address
    /* 0x04 */ int mOffset;
};

// Loaded in steps through disk callbacks: open, header, data, audio (in chunks through a staging
// area), meta data, then the pointers are fixed up and the load hooks told
class ResourceFile : public ResourceFileBase, public CircularNode {  // a node in the queue
public:
    ResourceFile(const char* name, unsigned long flags, PackablePoolBase* pool);
    virtual ~ResourceFile();
    virtual int getState();  // 0 loading, 1 failed, 2 loaded
    virtual const char* getName();
    virtual char* getData();  // the resources
    virtual StagedObject* getBlock();
    virtual void readStreamed(int offset, void* buffer, unsigned long size, void* callback);  // from the audio
    virtual void getUsage(FileUsage* out);
    virtual void release();  // unloads (or cancels) and deletes it

    void onOpened(int file);
    void onHeaderRead(int size);
    void onAuxRead(int size);
    void onLoaded(int unused);
    void onDataRead(int size);
    void startAuxRead();
    void readAuxChunk();
    void readMetaData();
    void onMetaRead(int size);
    void onAbort(int unused);
    void deleteSelf();
    void fail(const char* msg);

    // (0x00 ResourceFileBase; 0x04 CircularNode)
    /* 0x00C */ FixedString<0x104> mName;
    /* 0x110 */ int mFromEnd;  // flag 1: taken from the end of the pool
    /* 0x114 */ int mNoAudio;  // flag 2: the audio is streamed, not loaded
    /* 0x118 */ int mState;
    /* 0x11C */ PackablePoolBase* mPool;  // 0: the heap
    /* 0x120 */ PoolBlock* mPoolBlock;
    /* 0x124 */ StagedObject* mBlock;  // the pool block or one for the heap memory
    /* 0x128 */ int mDataSize;
    /* 0x12C */ BlockPos mData;
    /* 0x134 */ BlockPos mResources;
    /* 0x13C */ BlockPos mMetaData;
    /* 0x144 */ AramBlock* mAudio;  // in audio memory
    /* 0x148 */ int mAudioSize;
    /* 0x14C */ int mAudioOffset;  // in the file, when it is streamed
    /* 0x150 */ int mFile;  // -1: closed
};

// Something that is told about a type's resources as they are loaded and unloaded
class ResourceLoadHook {
public:
    ResourceLoadHook(unsigned long type);
    virtual ~ResourceLoadHook();
    // 0x8013C170
    virtual void onLoad(void* data, unsigned long size) {}
    // 0x8013C174
    virtual void onUnload(void* data, unsigned long size) {}

    /* 0x00 */ unsigned long mType;
    /* 0x04 */ ResourceLoadHook* mNext;
    /* 0x08 vtable */
};

static char s_headerBuffer[0x1000];  // the header
ResourceFileHeader* g_currentHeader = (ResourceFileHeader*)s_headerBuffer;  // the header being read
ResourceFile* g_loadingFile = 0;  // the file being loaded
int g_releasedWhileLoading = 0;  // release it once its current read is done
char* g_auxStaging = 0;  // where the audio is read to before it goes to audio memory
int g_auxReadOffset = 0;  // in the file
unsigned long g_auxRemaining = 0;
int g_auxDest = 0;  // in audio memory
PackablePoolBase* g_defaultPool = 0;
ResourceLoadHook* g_loadHooks = 0;
CircularNode g_loadQueue;  // files waiting to be loaded
extern void (*g_waitCallback)();  // runs while waiting (elem/mud/resourcemanager.cpp)
extern int g_useDosPaths;

void openFile(ResourceFile* file);

// The file whose queue node this is
static inline ResourceFile* fileOfNode(CircularNode* node)
{
    return node ? (ResourceFile*)((char*)node - 4) : 0;
}

// Starts the next file in the queue (frees the staging area when there is none)
static inline void loadNext()
{
    g_loadingFile = 0;
    if (g_loadQueue.empty() != 0) {
        memFreeAligned(g_auxStaging);
        g_auxStaging = 0;
    } else {
        CircularNode* node = g_loadQueue.next;
        ResourceFile* file;
        if ((!node->empty()) == 0) {
            file = 0;
        } else {
            unlinkNode(node);
            file = fileOfNode(node);
        }
        g_loadingFile = file;
        openFile(file);
    }
}

// 0x8013A414
ResourceFile::~ResourceFile()
{
    // NON-MATCHING: 7 of 62 instructions differ, starting before the call to memFreeAligned.
    if (!mPool) {
        memFreeAligned(mData.get());
    } else if (mPoolBlock) {
        mPool->freeBlock(mPoolBlock);
    }
    if (mBlock != mPoolBlock && mBlock) {
        delete mBlock;
    }
    if (mAudio) {
        freeAramBlock(mAudio);
    }
}

// 0x8013A50C
void ResourceFile::release()
{
    // NON-MATCHING: 25 of 99 instructions differ (ours has 3 fewer), starting before the call to
    // notifyUnloaded.
    switch (mState) {
    case 0:
        if (g_loadingFile == this) {
            g_releasedWhileLoading = 1;
            return;
        }
        unlinkNode(this);
        break;
    case 1:
        break;
    case 2: {
        for (int i = 0; i < ((MetaData*)mMetaData.get())->mCount; i++) {
            MetaResource* entry = &((MetaData*)mMetaData.get())->begin()[i];
            extern void notifyUnloaded(unsigned long type, void* data, unsigned long size);
            notifyUnloaded(entry->mType, mData.get() + entry->mOffset, entry->mSize);
        }
        mBlock->request(2);
        break;
    }
    }
    if (mFile != -1) {
        diskClose(mFile, new VoidCallback(this, &ResourceFile::deleteSelf));
    } else {
        delete this;
    }
}

// 0x8013B720
int ResourceFile::getState()
{
    return mState;
}

// 0x8013B728
const char* ResourceFile::getName()
{
    return mName.mText;
}

// 0x8013B780
// From the default pool without one
ResourceFile::ResourceFile(const char* name, unsigned long flags, PackablePoolBase* pool) : mName(name)
{
    mFromEnd = flags & 1;
    mNoAudio = flags >> 1 & 1;
    mState = 0;
    if (pool) {
        mPool = pool;
    } else {
        mPool = g_defaultPool;
    }
    mPoolBlock = 0;
    mBlock = 0;
    mDataSize = 0;
    mData.clear();
    mResources.clear();
    mMetaData.clear();
    mAudio = 0;
    mAudioSize = 0;
    mAudioOffset = 0;
    mFile = -1;
}

// 0x8013A698
// Queues it, and waits for it with wait set
ResourceFile* loadResourceFile(const char* name, unsigned long flags, int wait, PackablePoolBase* pool)
{
    ResourceFile* file = new ResourceFile(name, flags, pool);
    moveToBack(&g_loadQueue, file);
    if (!g_loadingFile) {
        loadNext();
    }
    checkReset();
    if (wait != 0) {
        while (file->getState() == 0) {
            int status = diskGetStatus();
            if (status != 5) {
                checkReset();
            }
            while (status != 0) {
                g_waitCallback();
                waitForFrame();
                status = diskGetStatus();
            }
            waitForFrame();
        }
    }
    return file;
}

// 0x8013A884
void ResourceFile::onOpened(int file)
{
    if (-1 == file) {
        mState = 1;
        loadNext();
    } else {
        mFile = file;
        diskRead(file, 0, s_headerBuffer, 0x1000, new ResultCallback(this, &ResourceFile::onHeaderRead));
    }
}

// 0x8013A978
void ResourceFile::onHeaderRead(int bytesRead)
{
    // NON-MATCHING: 57 of 172 instructions differ (ours has 5 fewer), starting before the call to
    // memAllocAligned.
    if (bytesRead != 0x1000) {
        fail("premature EOF while reading header");
    }
    int data = roundUpUnsigned(g_currentHeader->mDataSize, 0x20);
    int size = data + roundUpUnsigned(g_currentHeader->mMetaSize, 0x800);
    mPoolBlock = 0;
    char* area;
    if (mPool) {
        if (mFromEnd) {
            area = mPool->takeFromEnd(size);
        } else {
            mPoolBlock = mPool->allocate(size);
            area = 0;
            if (mPoolBlock) {
                area = (char*)mPoolBlock->mData;
            }
        }
    } else {
        area = (char*)memAllocAligned(0x20, size);
    }
    if (!area) {
        fail("couldn't allocate data area");
    }
    mDataSize = size;
    if (!mNoAudio && g_currentHeader->mAudioSize) {
        mAudio = allocAram();
        if (!mAudio) {
            fail("couldn't allocate audio memory");
        }
        mAudioSize = g_currentHeader->mAudioSize;
    }
    if (mPoolBlock) {
        mBlock = mPoolBlock;
    } else {
        mBlock = new StagedObject(area, size);
    }
    mData = BlockPos(mPoolBlock, area);
    mResources = BlockPos(mPoolBlock, area + g_currentHeader->mResourcesOffset);
    mMetaData = BlockPos(mPoolBlock, area + data);
    diskRead(mFile, g_currentHeader->mDataOffset, mData.get(),
        roundUpUnsigned(g_currentHeader->mDataSize, 0x800), new ResultCallback(this, &ResourceFile::onDataRead));
}

// 0x8013AC28
// Copies a chunk to audio memory and reads the next
void ResourceFile::onAuxRead(int size)
{
    unsigned long want = g_auxRemaining;
    if (want > 0x10000) {
        want = 0x10000;
    }
    if (size < (int)want) {
        fail("premature EOF while reading aux data");
    }
    copyToAramAndWait(g_auxDest, g_auxStaging, roundUp(want, 0x20));
    int used = size;
    if (used > (int)g_auxRemaining) {
        used = g_auxRemaining;
    }
    g_auxRemaining -= used;
    g_auxReadOffset += used;
    g_auxDest += used;
    if (g_auxRemaining != 0) {
        unsigned long next = g_auxRemaining;
        if (next > 0x10000) {
            next = 0x10000;
        }
        diskRead(mFile, g_auxReadOffset, g_auxStaging, roundUp(next, 0x800),
                    new ResultCallback(this, &ResourceFile::onAuxRead));
    } else {
        readMetaData();
    }
}

void checkHeader(const char* name, const ResourceFileHeader* h);
void linkResources(const ResourceFileHeader* h, int* meta, char* data, int audio);
void notifyLoaded(unsigned long type, void* data, unsigned long size);

// 0x8013AD54
void ResourceFile::onLoaded(int bytesRead)
{
    // NON-MATCHING: 37 of 103 instructions differ (ours has 5 fewer), starting before the call to
    // linkResources.
    mState = 2;
    mBlock->release();
    checkHeader(mName.mText, g_currentHeader);
    int audio = 0;
    if (mAudio) {
        audio = mAudio->mAddress;
    }
    linkResources(g_currentHeader, (int*)mMetaData.get(), mData.get(), audio);
    int i;
    for (i = 0; i < ((MetaData*)mMetaData.get())->mCount; i++) {
        MetaResource* entry = &((MetaData*)mMetaData.get())->begin()[i];
        notifyLoaded(entry->mType, mData.get() + entry->mOffset, entry->mSize);
    }
    loadNext();
}

// 0x8013AEF0
void ResourceFile::getUsage(FileUsage* out)
{
    // NON-MATCHING: 10 of 112 instructions differ (ours has 1 fewer), starting before the call to
    // FileUsage::getType.
    if (out) {
        *out = FileUsage();
        if (getState() == 2) {
            out->mDataSize = mDataSize;
            out->mAudioSize = mAudioSize;
            for (MetaResource* entry = ((MetaData*)mMetaData.get())->begin();
                 entry != ((MetaData*)mMetaData.get())->end(); entry++) {
                TypeUsage* type = out->getType(entry->mType, 1);
                if (entry->mOffset & 1) {
                    type->mAuxCount++;
                    type->mAuxSize += entry->mSize;
                    out->mAuxCount++;
                    out->mAuxSize += entry->mSize;
                } else {
                    type->mCount++;
                    type->mSize += entry->mSize;
                    out->mCount++;
                    out->mSize += entry->mSize;
                }
            }
        }
    }
}

// 0x8013B0B0
// A file released while loading is released now
void ResultCallback::onDone(int result)
{
    if (!(!g_releasedWhileLoading)) {
        ResourceFile* file = mFile;
        g_releasedWhileLoading = 0;
        loadNext();
        file->release();
    } else {
        (mFile->*mMethod)(result);
    }
    delete this;
}

// 0x8013B86C
char* ResourceFile::getData()
{
    if (getState() == 2) {
        int ready = mBlock->mState != 3;
        if (ready) {
            return mResources.get();
        }
    }
    return 0;
}

// 0x8013B8FC
StagedObject* ResourceFile::getBlock()
{
    return mBlock;
}

// 0x8013B904
void ResourceFile::readStreamed(int offset, void* buffer, unsigned long size, void* callback)
{
    diskRead(mFile, mAudioOffset + offset, buffer, size, (DiskCallback*)callback);
}

// 0x8013B930
void openFile(ResourceFile* file)
{
    diskOpen(file->mName.mText, new ResultCallback(file, &ResourceFile::onOpened));
}

// 0x8013B99C
void ResourceFile::onDataRead(int size)
{
    if ((unsigned long)size < g_currentHeader->mDataSize) {
        fail("premature EOF while reading resources");
    } else if (!mNoAudio && g_currentHeader->mAudioSize) {
        startAuxRead();
    } else {
        readMetaData();
    }
}

// 0x8013B9FC
// The audio goes through a 64 KB staging area
void ResourceFile::startAuxRead()
{
    if (!g_auxStaging) {
        g_auxStaging = (char*)memAllocAligned(0x20, 0x10000);
        if (!g_auxStaging) {
            fail("couldn't allocate aux data staging area");
        }
    }
    g_auxReadOffset = g_currentHeader->mAudioOffset;
    g_auxRemaining = g_currentHeader->mAudioSize;
    g_auxDest = mAudio->mAddress;
    readAuxChunk();
}

// 0x8013BA8C
void ResourceFile::readAuxChunk()
{
    unsigned long size = g_auxRemaining;
    if (size > 0x10000) {
        size = 0x10000;
    }
    diskRead(mFile, g_auxReadOffset, g_auxStaging, roundUp(size, 0x800),
                new ResultCallback(this, &ResourceFile::onAuxRead));
}

// 0x8013BB2C
void ResourceFile::readMetaData()
{
    // NON-MATCHING: 10 of 44 instructions differ (ours has 1 fewer), starting before the call to
    // roundUpUnsigned.
    diskRead(mFile, g_currentHeader->mMetaOffset, mMetaData.get(),
                roundUpUnsigned(g_currentHeader->mMetaSize, 0x800), new ResultCallback(this, &ResourceFile::onMetaRead));
}

// 0x8013BBDC
// Closes the file unless the audio is streamed from it
void ResourceFile::onMetaRead(int size)
{
    if ((unsigned long)size < g_currentHeader->mMetaSize) {
        fail("premature EOF while reading meta data");
    }
    if (mNoAudio) {
        mAudioOffset = g_currentHeader->mAudioOffset;
        onLoaded(0);
    } else {
        int file = mFile;
        mFile = -1;
        diskClose(file, new ResultCallback(this, &ResourceFile::onLoaded));
    }
}

// 0x8013BC94
void ResourceFile::onAbort(int unused)
{
    loadNext();
    release();
}

// 0x8013BD38
void ResourceFile::deleteSelf()
{
    delete this;
}

// 0x8013BD78
void ResourceFile::fail(const char* msg)
{
    g_waitCallback();
    fatalError("load of \"%s\" failed: %s\n", getName(), msg);
}

// 0x8013BDCC
void VoidCallback::onDone(int result)
{
    (mFile->*mMethod)();
    delete this;
}

// 0x8013BE60
TypeUsage::TypeUsage() : mAuxSize(0), mType(0), mCount(0), mSize(0), mAuxCount(0)
{
}

// 0x8013B1D8
// The type's entry, added in order with make set (0 without)
TypeUsage* FileUsage::getType(unsigned long type, int make)
{
    TypeUsage* entry = std::lower_bound(mTypes, mTypes + nTypes, type, typeLess);
    if (entry == mTypes + nTypes || entry->mType != type) {
        if (!make) {
            return 0;
        }
        ELEM_ASSERT_MSG(707, nTypes < MAX_TYPES, "Too many resource types defined - bump the constant!");
        std::copy_backward(entry, mTypes + nTypes, mTypes + nTypes + 1);
        nTypes++;
        *entry = TypeUsage();
        entry->mType = type;
    }
    return entry;
}

// 0x8013B368
void checkHeader(const char* name, const ResourceFileHeader* header)
{
    // NON-MATCHING: 8 of 102 instructions differ, starting before the call to fatalError.
    if (header->mMagic != 0x7265730A) {
        fatalError("Resource file \"%s\" appears to be corrupted", name);
    }
    if ((header->mVersion.mWord & 0xFFFF0000) != 0x07000000) {
        fatalError("Mismatched resource file version in \"%s\", expected %d.%d but found %d.%d", name, 7, 0,
                    header->mVersion.mParts.mMajor, header->mVersion.mParts.mMinor);
    }
    unsigned int arch = header->mVersion.mParts.mArch;
    if (arch != 3) {
        const char* names[4] = {"XBox", "PC", "PS2", "GameCube"};
        if (arch < 4) {
            fatalError("Resource file \"%s\" is for the %s, but this is a %s", name, names[arch], names[3]);
        }
        fatalError("Resource file \"%s\" is for a bogus architecture (%d)", name, arch);
    }
    for (unsigned int i = 0; i < header->mTypeCount; i++) {
        const ResourceFileType* type = &header->mTypes[i];
        ResourceSpec* spec = findResourceSpec(type->mTag);
        if (spec) {
            //! @bug: these two messages print the expected and found values (%d %d) without
            //! passing them
            if (type->mVersion != spec->version) {
                fatalError("Mismatched resource versions for '%.4s' in \"%s\": expected %d but found %d", type, name);
            }
            if (type->mAlignment != spec->alignment) {
                fatalError("Mismatched resource alignments for '%.4s' in \"%s\": expected %d but found %d", type, name);
            }
        } else {
            registerResourceSpec(type->mTag, type->mVersion, type->mAlignment);
        }
    }
}

// 0x8013B500
void linkResources(const ResourceFileHeader* header, int* meta, char* data, int audio)
{
    // NON-MATCHING: the original keeps data and audio in saved registers and computes the word's
    // address for cases 0 and 2 before the sign test (`add r10, r8, r11`); ours indexes it
    MetaData* metaData = (MetaData*)meta;
    for (int i = 0; i < metaData->mCount; i++) {
        MetaResource* entry = &metaData->begin()[i];
        if (entry->mFixups.mCount) {
            if (entry->mOffset & 1) {
                fatalError("Can't resolve fixups in the auxilary resource section.");
            }
            char* base = data + entry->mOffset;
            for (int fixup = 0; fixup < entry->mFixups.mCount; fixup++) {
                const long word = entry->mFixups.offsets()[fixup];
                unsigned long off = word & 0x7FFFFFFC;
                if ((int)word < 0) {
                    switch (word & 3) {
                    case 0:
                    case 2:
                        *(int*)(base + off) += (int)data;
                        break;
                    case 1:
                        *(int*)(base + off) += audio;
                        break;
                    case 3:
                        fatalError("Can't handle extern fixups yet.");
                    }
                } else {
                    switch (word & 3) {
                    case 0:
                        break;
                    case 2:
                        break;
                    case 1:
                        fatalError("Can't handle relative fixups into the auxiliary section.");
                    case 3:
                        fatalError("Can't handle extern fixups yet.");
                    }
                }
            }
        }
    }
}

// 0x8013BE80
bool typeLess(const TypeUsage& usage, unsigned long type)
{
    return usage.mType < type;
}

// 0x8013BE94
FileUsage::FileUsage() : nTypes(0), mDataSize(0), mAudioSize(0), mCount(0), mSize(0), mAuxCount(0), mAuxSize(0)
{
    
}

// 0x8013BEE4
void FileUsage::add(const FileUsage& other)
{
    mDataSize += other.mDataSize;
    mAudioSize += other.mAudioSize;
    mCount += other.mCount;
    mSize += other.mSize;
    mAuxCount += other.mAuxCount;
    mAuxSize += other.mAuxSize;
    for (unsigned int i = 0; i < other.nTypes; i++) {
        const TypeUsage& from = other.mTypes[i];
        TypeUsage* to = getType(from.mType, 1);
        to->mCount += from.mCount;
        to->mSize += from.mSize;
        to->mAuxCount += from.mAuxCount;
        to->mAuxSize += from.mAuxSize;
    }
}

// 0x8013BFE8
void setUseDosPaths(int use)
{
    g_useDosPaths = use;
}

// 0x8013BFF0
void createDefaultPool(int size, int count)
{
    g_defaultPool = PackablePool::make(size, count);
}

// 0x8013C014
void destroyDefaultPool()
{
    if (g_defaultPool) {
        delete g_defaultPool;
    }
    g_defaultPool = 0;
}

// 0x8013C060
void packDefaultPool()
{
    if (g_defaultPool) {
        g_defaultPool->pack();
    }
}

// 0x8013C0A0
void defaultPoolOutOfMemory()
{
    if (g_defaultPool) {
        g_defaultPool->onOutOfMemory();
    }
}

// 0x8013C0E0
// At the front of the list
ResourceLoadHook::ResourceLoadHook(unsigned long type) : mType(type), mNext(g_loadHooks)
{
    g_loadHooks = this;
}

// 0x8013C104
ResourceLoadHook::~ResourceLoadHook()
{
    ResourceLoadHook** link = &g_loadHooks;
    do {
        if (!*link) {
            fatalError("Destroying a ResourceLoadHook that wasn't constructed?");
        }
        if (*link == this) {
            break;
        }
        //! @bug: steps to this hook's own link instead of the next hook's (&(*link)->mNext), so a
        // hook that isn't first in the list is never found: this loops forever, or fails with the
        // error above when the hook is the last one
        link = &mNext;
    } while (1);
    *link = mNext;
}

// 0x8013C178
// The hooks for its type
void notifyLoaded(unsigned long type, void* data, unsigned long size)
{
    for (ResourceLoadHook* hook = g_loadHooks; hook; hook = hook->mNext) {
        if (hook->mType == type) {
            hook->onLoad(data, size);
        }
    }
}

// 0x8013C1EC
void notifyUnloaded(unsigned long type, void* data, unsigned long size)
{
    for (ResourceLoadHook* hook = g_loadHooks; hook; hook = hook->mNext) {
        if (hook->mType == type) {
            hook->onUnload(data, size);
        }
    }
}

// 0x8013C260
extern "C" unsigned long roundUpUnsigned(unsigned long value, unsigned long align)
{
    return (value + align - 1) & -align;
}

// 0x8013C274
extern "C" int roundUp(int value, int align)
{
    return (value + align - 1) & -align;
}
