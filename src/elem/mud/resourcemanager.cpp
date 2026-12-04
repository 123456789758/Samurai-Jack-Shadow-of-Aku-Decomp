#line 2 "c:/ad/jack/src/elem/mud/resourcemanager.cpp"
// The resource manager: sets of loaded resource files (one of them permanent), finding resources
// by name and type in them, and switching the permanent set to a new list of files, whose old
// files are unloaded once nothing uses their memory. load is real (__FUNCTION__); the rest are
// made up.
#include "elem/macros.h"
#include <new>
#include <string.h>
#include <vector>
#include <list>
#include <set>
#include <algorithm>
#include "elem/bent/packablepool.h"
#include "elem/bent/taskmanager.h"
#include "elem/bent/scope.h"
#include "elem/bent/debug.h"
#include "elem/mud/resourcemanager.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"

ELEM_RESTYPE(FOURCC('i', 'n', 'd', 'x'), 4, 8);

int diskGetStatus();
void waitForFrame();
struct ResourceIndex;
void* findIndexEntry(const ResourceIndex* index, const char* name);  // a file's index entry
extern PackablePoolBase* g_defaultPool;  // elem/mud/ResourceFile.cpp
extern void (*g_waitCallback)();

class ResourceFile {  // a resource file (elem/mud/ResourceFile.cpp)
public:
    virtual ~ResourceFile();
    virtual int getState();
    virtual const char* getName();
    virtual char* getData();
    virtual StagedObject* getBlock();
    virtual void readStreamed(int offset, void* buffer, unsigned long size, void* callback);
    virtual void getUsage(void* out);
    virtual void release();
};

ResourceFile* loadResourceFile(const char* name, unsigned long flags, int wait, PackablePoolBase* pool);

// A file of a set
struct SetEntry {
    SetEntry(ResourceFile* file, const FileName& name, int permanent, int searchable)
        : mFile(file), mName(name), mPermanent(permanent), mSearchable(searchable)
    {
    }
    const char* getName() const;  // the file's

    /* 0x000 */ ResourceFile* mFile;
    /* 0x004 */ FileName mName;
    /* 0x108 */ int mPermanent;  // kept when the permanent set changes
    /* 0x10C */ int mSearchable;  // findResource looks in it
};

bool operator==(const SetEntry& entry, ResourceFile* file)
{
    return entry.mFile == file;
}

bool operator==(const SetEntry& entry, const char* name)
{
    return strcmp(entry.mName.mText, name) == 0;
}

// A set of resource files
class ResourceSet {
public:
    ResourceSet(int size, int count);
    ResourceSet(PackablePoolBase* pool);
    ResourceSet(const ResourceSet& other);
    ~ResourceSet();
    ResourceFile* load(const char* name, int permanent, int wait);  // real (__FUNCTION__)
    void unloadAll();
    SetEntry* findEntry(ResourceFile* file);
    SetEntry* findEntry(const char* name);
    void unload(const char* name);
    void unload(ResourceFile* file);
    void removeEntry(SetEntry* entry);  // releases it
    void removeEntries(SetEntry* first, SetEntry* last, int release);
    void setSearchable(int on);  // all of them
    void setSearchable(const char* name, int on);
    SetEntry* begin();
    SetEntry* end();

    /* 0x00 */ PackablePoolBase* mPool;
    /* 0x04 */ std::vector<SetEntry> mEntries;
    /* 0x14 */ int mSearchable;  // for the files loaded later
    /* 0x18 */ int mOwnsPool;
};

// Unloads the files waiting for it once their memory is free (every frame while there are any)
class UnloadTask : public Task {
public:
    // 0x8013F08C: the implicit destructor
    UnloadTask();
    virtual void update();
};

std::list<ResourceSet> g_resourceSets;
std::list<ResourceFile*> g_filesToUnload;
FileNameSet g_filesToLoad;  // loaded into the permanent set once those are unloaded
UnloadTask g_unloadTask;
ResourceSet* g_permanentSet = 0;  // made from the default pool when it is first needed

static inline ResourceSet* permanentSet()
{
    extern ResourceSet* createResourceSet(PackablePoolBase* pool);
    if (!g_permanentSet) {
        g_permanentSet = createResourceSet(g_defaultPool);
    }
    return g_permanentSet;
}

// 0x8013C36C
// With a pool of its own
ResourceSet* createResourceSet(int size, int count)
{
    ResourceSet set(size, count);
    g_resourceSets.push_back(set);
    set.mOwnsPool = 0;  // the list'set copy owns the pool now
    return &g_resourceSets.back();
}

// 0x8013C40C
ResourceSet* createResourceSet(PackablePoolBase* pool)
{
    ResourceSet set(pool);
    g_resourceSets.push_back(set);
    return &g_resourceSets.back();
}

// 0x8013C4A0
void destroyResourceSet(ResourceSet* set)
{
    std::list<ResourceSet>::iterator it;
    for (it = g_resourceSets.begin(); it != g_resourceSets.end(); ++it) {
        if (&*it == set) {
            g_resourceSets.erase(it);
            return;
        }
    }
}

// 0x8013C548
ResourceSet::~ResourceSet()
{
    unloadAll();
    if (mOwnsPool && mPool) {
        delete mPool;
    }
}

// 0x8013C620
ResourceFile* ResourceSet::load(const char* name, int permanent, int wait)
{
    // NON-MATCHING: 27 of 193 instructions differ (ours has 1 fewer), starting before the call to
    // __14Class_80181E2CPCciT1.
    ELEM_SCOPE(209);
    unsigned long priority;
    if (permanent) {
        priority = 1;
    } else {
        priority = 0;
    }
    ResourceFile* file = loadResourceFile(name, priority, wait, mPool);
    mEntries.push_back(SetEntry(file, name, permanent, mSearchable));
    return file;
}

// 0x8013C924
void ResourceSet::unloadAll()
{
    for (SetEntry* entry = begin(); entry != end(); entry++) {
        entry->mFile->release();
    }
    mEntries.clear();
}

void* findInFile(const char* name, unsigned long type, ResourceFile* f);

// 0x8013C9B0
// The first in the searchable files of a set, or of all the searchable sets
void* findResource(const char* name, unsigned long type, ResourceSet* set)
{
    if (name && *name) {
        if (set) {
            if (set->mSearchable) {
            for (SetEntry* entry = set->mEntries.begin(); entry != set->mEntries.end(); entry++) {
                void* resource;
                if (entry->mSearchable && (resource = findInFile(name, type, entry->mFile)) != 0) {
                    return resource;
                }
            }
            return 0;
        }
        } else {
            std::list<ResourceSet>::iterator it;
            for (it = g_resourceSets.begin(); it != g_resourceSets.end(); ++it) {
                if ((*it).mSearchable) {
                    for (SetEntry* entry = (*it).mEntries.begin(); entry != (*it).mEntries.end(); entry++) {
                        void* resource;
                        if (entry->mSearchable && (resource = findInFile(name, type, entry->mFile)) != 0) {
                            return resource;
                        }
                    }
                }
            }
        }
    }
    return 0;
}

// 0x8013CAF0
// Unloads the files whose memory is free; once all are, loads the waiting ones
void updateUnloads()
{
    std::list<ResourceFile*>::iterator next;
    std::list<ResourceFile*>::iterator it = g_filesToUnload.begin();
    while (it != g_filesToUnload.end()) {
        next = it;
        ++next;
        ResourceFile* file = *it;
        if (file->getBlock()->request(1)) {
            file->release();
            g_filesToUnload.erase(it);
        }
        it = next;
    }
    if (!g_filesToUnload.empty()) {
        g_unloadTask.start();
    } else {
        if (g_filesToLoad.size()) {
            packDefaultPool();
            ResourceSet* set = permanentSet();
            for (FileNameSet::iterator name = g_filesToLoad.begin(); name != g_filesToLoad.end(); ++name) {
                set->load((*name).mText, 0, 0);
            }
            g_filesToLoad.clear();
        }
    }
}

int isLoading(ResourceSet* s);

// Queues the files that aren't in the new list for unloading
struct UnloadIfNotListed {
    UnloadIfNotListed(const FileNameSet& names)
    {
        mNames = &names;
    }
    bool operator()(SetEntry& entry) const
    {
        if (entry.mPermanent != 0 || mNames->find(entry.mName) != mNames->end()) {
            return false;
        }
        g_filesToUnload.push_back(entry.mFile);
        entry.mFile = 0;
        return true;
    }

    /* 0x00 */ const FileNameSet* mNames;
};

void setPermanentFiles(const FileNameSet& names, int wait)
{
    // NON-MATCHING: ours calls ResourceSet::end where the original inlines it; the
    // original's stack frame is 0x8 bytes smaller; 46 of 199 instructions differ (ours has 1 more),
    // starting before the call to createResourceSet.
    ResourceSet* set = permanentSet();
    SetEntry* end = std::remove_if(set->mEntries.begin(), set->mEntries.end(), UnloadIfNotListed(names));
    set->mEntries.erase(end, set->mEntries.end());
    FileNameSet::iterator hint = g_filesToLoad.end();
    for (FileNameSet::const_iterator name = names.begin(); name != names.end(); ++name) {
        const char* text = (*name).mText;
        if (std::find(set->begin(), set->end(), text) == set->end()) {
            hint = g_filesToLoad.insert(hint, *name);
        }
    }
    updateUnloads();
    if (wait) {
        while (isLoading(0)) {
            if (diskGetStatus() == 5) {
                g_waitCallback();
                fatalError("fatal error while loading resource file set.");
            }
            waitForFrame();
        }
    }
}

// 0x8013CFF4
// The names of the permanent set's files
void getPermanentFiles(FileNameSet& out)
{
    ResourceSet* set = permanentSet();
    out.clear();
    for (SetEntry* entry = set->mEntries.begin(); entry != set->mEntries.end(); entry++) {
        out.insert(out.end(), entry->mName);
    }
}

// 0x8013D0B8
// Whether a file is loading (or waiting to be unloaded, for all sets)
int isLoading(ResourceSet* set)
{
    if (set) {
        for (SetEntry* entry = set->mEntries.begin(); entry != set->mEntries.end(); entry++) {
            if (!entry->mFile->getState()) {
                return 1;
            }
        }
    } else {
        if (!g_filesToUnload.empty()) {
            return 1;
        }
        std::list<ResourceSet>::iterator it;
        for (it = g_resourceSets.begin(); it != g_resourceSets.end(); ++it) {
            for (SetEntry* entry = (*it).mEntries.begin(); entry != (*it).mEntries.end(); entry++) {
                if (!entry->mFile->getState()) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

// 0x8013D1DC
// Waits for it
void addPermanentFile(const char* name)
{
    FileNameSet names;
    getPermanentFiles(names);
    names.insert(FileName(name));
    setPermanentFiles(names, 1);
}

// 0x8013E908
ResourceSet::ResourceSet(const ResourceSet& other)
    : mPool(other.mPool), mEntries(other.mEntries), mSearchable(other.mSearchable), mOwnsPool(other.mOwnsPool)
{
}

// 0x8013EA38
std::list<ResourceSet>::iterator setsBegin()
{
    return g_resourceSets.begin();
}

// 0x8013EA4C
std::list<ResourceSet>::iterator setsEnd()
{
    return g_resourceSets.end();
}

// 0x8013EA5C
ResourceSet::ResourceSet(int size, int count) : mPool(0), mOwnsPool(1), mSearchable(1)
{
    mPool = PackablePool::make(size, count);
}

// 0x8013EAC0
ResourceSet::ResourceSet(PackablePoolBase* pool) : mPool(pool), mSearchable(1), mOwnsPool(0)
{
}

// 0x8013EAF4
SetEntry* ResourceSet::findEntry(ResourceFile* file)
{
    ResourceFile* const& key = file;
    return std::find(begin(), end(), key);
}

// 0x8013EB44
SetEntry* ResourceSet::findEntry(const char* name)
{
    const char* const& key = name;
    return std::find(begin(), end(), key);
}

// 0x8013EB94
void ResourceSet::unload(const char* name)
{
    const char* const& key = name;
    SetEntry* entry = std::find(begin(), end(), key);
    if (entry != end()) {
        removeEntry(entry);
    }
}

// 0x8013EC04
void ResourceSet::unload(ResourceFile* file)
{
    ResourceFile* const& key = file;
    SetEntry* entry = std::find(begin(), end(), key);
    if (entry != end()) {
        removeEntry(entry);
    }
}

// 0x8013EC74
void ResourceSet::removeEntry(SetEntry* entry)
{
    entry->mFile->release();
    mEntries.erase(entry);
}

// 0x8013ED70
void ResourceSet::removeEntries(SetEntry* first, SetEntry* last, int release)
{
    if (release) {
        for (SetEntry* entry = first; entry != last; entry++) {
            entry->mFile->release();
        }
    }
    mEntries.erase(first, last);
}

// 0x8013EE94
const char* SetEntry::getName() const
{
    return mFile->getName();
}

// 0x8013EECC
void ResourceSet::setSearchable(int on)
{
    for (SetEntry* entry = begin(); entry != end(); entry++) {
        entry->mSearchable = on;
    }
    mSearchable = on;
}

// 0x8013EF20
void ResourceSet::setSearchable(const char* name, int on)
{
    const char* const& key = name;
    SetEntry* entry = std::find(begin(), end(), key);
    if (entry != end()) {
        entry->mSearchable = on;
    }
}

// 0x8013EF8C
SetEntry* ResourceSet::begin()
{
    return mEntries.begin();
}

// 0x8013EF94
SetEntry* ResourceSet::end()
{
    return mEntries.end();
}

// 0x8013EF9C
ResourceSet* getPermanentSet()
{
    return permanentSet();
}

// A self-relative pointer
static inline char* relPointer(int* ptr)
{
    return (char*)ptr + *ptr;
}

// 1 is the null offset
static inline char* relPointerOrNull(int* ptr)
{
    return *ptr == 1 ? 0 : relPointer(ptr);
}

// 0x8013EFD4
// Through the file's index, once it is loaded
void* findInFile(const char* name, unsigned long type, ResourceFile* file)
{
    if (file->getState() == 2) {
        char* data = file->getData();
        if (!data) {
            return 0;
        }
        int* entry = (int*)findIndexEntry((const ResourceIndex*)data, name);
        if (entry && (unsigned long)entry[1] == type) {
            return relPointerOrNull(&entry[2]);
        }
    }
    return 0;
}

// 0x8013F0AC
UnloadTask::UnloadTask() : Task(getTaskManager(), 9)
{
}

// 0x8013F0F8
void UnloadTask::update()
{
    updateUnloads();
}

// 0x8013F118
void loadPermanent(const char* name, int wait)
{
    // NON-MATCHING: the original calls ResourceSet::begin, ResourceSet::end
    // where ours inlines it; the original's stack frame is 0x8 bytes larger; 23 of 42 instructions
    // differ (ours has 6 fewer), starting before the call to createResourceSet.
    ResourceSet* set = permanentSet();
    if (std::find(set->begin(), set->end(), name) != set->mEntries.end()) {
        fatalError("Can't permanently load a file that is already loaded: %s", name);
    }
    set->load(name, 1, wait);
}

// 0x8013F1C0
void setWaitCallback(void (*callback)())
{
    g_waitCallback = callback;
}

#include "elem/unk_static48.h"
