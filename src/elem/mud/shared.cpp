#line 2 "c:/ad/jack/src/elem/mud/shared.cpp"
// Named shared float variables: a registry (a hash map from names to variables), listeners that
// are told about changes, and saving and loading all of them.
#include <new>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <hash_map>
#include "elem/mud/shared.h"
#include "elem/bent/scratch.h"
#include "elem/bent/boxtree.h"
#include "elem/bent/debug.h"

unsigned long hashLookup2(const unsigned char* s, unsigned long n, unsigned long seed);  // elem/bent/hash.h

// A variable's name (the key)
class SharedVarName {
public:
    enum { BUFFER_SIZE = 80 };  // real (assert)
    SharedVarName() { (*(mText + 0)) = 0; }
    SharedVarName(const char* text)
    {
        if (text) {
            strlcpy(mText, text, BUFFER_SIZE);
        } else {
            mText[0] = 0;
        }
    }
    SharedVarName(const SharedVarName& other)
    {
        const char* text = other.mText;
        if (!(!text)) {
            strlcpy(mText, text, BUFFER_SIZE);
        } else {
            mText[0] = 0;
        }
    }

    /* 0x00 */ char mText[BUFFER_SIZE];
};

struct SharedVarNameHash {
    unsigned long operator()(const SharedVarName& name) const { return hashLookup2((const unsigned char*)name.mText, strlen(name.mText), 0); }
};

struct SharedVarNameEqual : std::binary_function<SharedVarName, SharedVarName, bool> {
    bool operator()(const SharedVarName& first, const SharedVarName& second) const
    {
        return 0 == strcmp(first.mText, second.mText);
    }
};

typedef std::hash_map<SharedVarName, SharedVar*, SharedVarNameHash, SharedVarNameEqual> SharedVarMap;

void deleteSharedVars();

// The registry: its implicit constructor is too big to inline (out of line after the deferred
// functions), and its destructor releases every variable
class SharedVarRegistry : public SharedVarMap {
public:
    // 0x80142540: the implicit constructor
    ~SharedVarRegistry() { deleteSharedVars(); }
};

static inline SharedVarMap& getRegistry()
{
    static SharedVarRegistry registry;
    return registry;
}

inline SharedVar::SharedVar() : mValue(0.0f) {}

// The save format's version, and an unreferenced zero word after it
// (extern: emitted where it is defined, so the file's .sdata2 objects come before
// elem/unk_static88.h's block as in the original)
extern const int g_sharedVarVersion = 1;
extern const int lbl_803C26E4 = 0;

// 0x80140E00
// The name of a variable
const char* getVariableName(const SharedVar* var)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 23 of 73 instructions differ
    // (ours has 3 fewer), starting before the call to __14Class_80142540.
    SharedVarMap& registry = getRegistry();
    for (SharedVarMap::iterator it = registry.begin(); registry.end() != it; ++it) {
        if ((*it).second == var) {
            return (*it).first.mText;
        }
    }
    return "<unknown>";
}

// 0x80140F24
void removeListener(SharedVar* var, SharedVarListener* listener)
{
    // NON-MATCHING: 13 of 46 instructions differ (ours has 1 more), starting before the call to
    // _M_deallocate.
    var->mListeners.remove(listener);
}

// 0x80140FD8
void SharedVar::notify()
{
    std::list<SharedVarListener*>::iterator it = mListeners.begin();
    while (it != mListeners.end()) {
        SharedVarListener* listener = *it++;
        listener->onChanged();
    }
}

// 0x80141064
// Tells the listeners the variable is going, and drops them
void releaseListeners(SharedVar* var)
{
    while (!var->mListeners.empty()) {
        SharedVarListener* listener = var->mListeners.front();
        var->mListeners.pop_front();
        listener->onReleased();
    }
}

// 0x80141108
SharedVar* findSharedVar(const char* name)
{
    SharedVar*& var = getRegistry()[SharedVarName(name)];
    if (var == 0) {
        var = new SharedVar;
    }
    return var;
}

// 0x801412A4
void saveSharedVars(FILE* file)
{
    SharedVarMap& map = getRegistry();
    fwrite(&g_sharedVarVersion, 4, 1, file);
    SharedVarMap::iterator it;
    for (it = map.begin(); it != map.end(); ++it) {
        unsigned long length = strlen((*it).first.mText);
        fwrite(&length, 4, 1, file);
        fwrite((*it).first.mText, 1, strlen((*it).first.mText), file);
        fwrite((*it).second, 4, 1, file);
    }
    int end = -1;
    fwrite(&end, 4, 1, file);
}

// 0x8014144C
void fn_8014144C(FILE* file)
{
    // NON-MATCHING: the original calls SharedVar::notify where ours inlines it; 33 of 208
    // instructions differ (ours has 25 more), starting before the call to
    // SharedVar::notify.
    SharedVarMap& registry = getRegistry();
    SharedVarMap::iterator it;
    for (it = registry.begin(); it != registry.end(); ++it) {
        (*it).second->mValue = 0.0f;
    }
    int version;
    fread(&version, 4, 1, file);
    if (version == 1) {
        SharedVarName name;
        int len;
        while (fread(&len, 4, 1, file)) {
            ELEM_ASSERT(150, len < name.BUFFER_SIZE);
            if (len < 0) {
                break;
            }
            fread(name.mText, 1, len, file);
            name.mText[len] = 0;
            float value;
            fread(&value, 4, 1, file);
            findSharedVar(name.mText)->mValue = value;
        }
    }
    for (it = registry.begin(); registry.end() != it; ++it) {
        (*it).second->notify();
    }
}

// 0x80141728
void deleteSharedVars()
{
    SharedVarMap& map = getRegistry();
    SharedVarMap::iterator it;
    for (it = map.begin(); it != map.end(); ++it) {
        SharedVar* var = (*it).second;
        releaseListeners(var);
        delete var;
    }
    map.clear();
}

// 0x80141880
void listNames(ScratchVector<const char*>& out)  // lists the names
{
    SharedVarMap& registry = getRegistry();
    out.clear();
    for (SharedVarMap::iterator it = registry.begin(); it != registry.end(); ++it) {
        out.push_back((*it).first.mText);
    }
}

// 0x801425D4
void addListener(SharedVar* var, SharedVarListener* listener)
{
    var->mListeners.push_front(listener);
}

// 0x80142638
// getVariableName out of line
const char* getSharedVarName(const SharedVar* var)
{
    return getVariableName(var);
}

#include "elem/unk_static88.h"
