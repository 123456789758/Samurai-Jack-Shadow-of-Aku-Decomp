#line 2 "c:/ad/jack/src/elem/bent/settings.cpp"
// The file name is made up (the original's isn't known).
// The settings registry (elem/settings.h).
#include <new>
#include <string.h>
#include <algorithm>
#include "elem/bent/linearalloc.h"
#include "elem/settings.h"

// Fixed-capacity array, constructed in place
template <class T, int N>
class FixedArray {
public:
    FixedArray() : mEnd(mData) {}
    ~FixedArray() { clear(); }
    T* begin() { return mData; }
    T* end() { return mEnd; }
    int size() const { return mEnd - mData; }
    T& operator[](int i) { return mData[i]; }
    void push_back(const T& value)
    {
        new (&mData[size()]) T(value);
        ++mEnd;
    }
    void erase(T* first, T* last)
    {
        for (T* it = first; it != last; ++it) {
            it->~T();
        }
        std::copy(last, end(), first);  // its inline layers keep __tcf_0 from being deferred
        mEnd -= last - first;
    }
    void clear() { erase(begin(), end()); }

    union {
        /* 0x000 */ T mData[N];
        double mAlign;  // the storage is 8-aligned (the 4 bytes after mEnd are padding)
    };
    /* N * sizeof(T) */ T* mEnd;
};

static inline bool nameLess(const char* left, const char* right) { return strcmp(left, right) < 0; }

// Orders settings by name. The reference parameters and the helper give the sort functions the
// original's inlining (and register allocation in __introsort_loop).
struct SettingLess {
    bool operator()(Setting* const& left, Setting* const& right) const
    {
        return nameLess(left->mName, right->mName);
    }
    bool operator()(const Setting* left, const char* name) const { return strcmp(left->mName, name) < 0; }
};

inline void* operator new(size_t size, LinearAllocator& alloc) throw()
{
    return alloc.allocate(size);
}

class SettingRegistry {
public:
    SettingRegistry() { mPool.initOwned(0x15E0); }
    ~SettingRegistry() { memFree(mPool.mOwned); }
    Setting* find(const char* name)
    {
        Setting** it = std::lower_bound(mSettings.begin(), mSettings.end(), name, SettingLess());
        if (it != mSettings.end() && strcmp((*it)->mName, name) == 0) {
            return *it;
        }
        return 0;
    }
    Setting* findOrAdd(const char* name)
    {
        Setting** it = std::lower_bound(mSettings.begin(), mSettings.end(), name, SettingLess());
        if (it != mSettings.end() && strcmp((*it)->mName, name) == 0) {
            return *it;
        }
        Setting* entry = new (mPool) Setting(name);
        mSettings.push_back(entry);
        std::sort(mSettings.begin(), mSettings.end(), SettingLess());
        return entry;
    }

    /* 0x000 */ FixedArray<Setting*, 200> mSettings;  // sorted by name
    /* 0x328 */ LinearAllocator mPool;  // the Setting objects
};

// 0x801840F0
SettingRegistry& getSettingRegistry()
{
    static SettingRegistry registry;
    return registry;
}

// 0x80183234
SettingHandle::SettingHandle(const char* name)
{
    mSetting = getSettingRegistry().findOrAdd(name);
}

// 0x80183390
SettingHandle::SettingHandle(const char* name, int value, int min, int max, void (*callback)(int))
{
    mSetting = getSettingRegistry().findOrAdd(name);
    mSetting->mValue = value;
    mSetting->mMin = min;
    mSetting->mMax = max;
    mSetting->mCallback = callback;
}

// 0x80183518
SettingHandle::SettingHandle(const char* name, int value, int min, int max, int flag, void (*callback)(int))
{
    mSetting = getSettingRegistry().findOrAdd(name);
    mSetting->mValue = value;
    mSetting->mMin = min;
    mSetting->mMax = max;
    mSetting->mCallback = callback;
    if (flag > 0) {
        mSetting->mFlag = 0;
    }
}

// 0x801836B8
SettingHandle::SettingHandle(const char* name, int value, int min, int max, const char** labels,
                             void (*callback)(int))
{
    mSetting = getSettingRegistry().findOrAdd(name);
    mSetting->mValue = value;
    mSetting->mMin = min;
    mSetting->mMax = max;
    mSetting->mLabels = labels;
    mSetting->mCallback = callback;
}

// 0x8018384C
SettingHandle::SettingHandle(const char* name, int value, int min, int max, const char** labels, int flag,
                               void (*callback)(int))
{
    mSetting = getSettingRegistry().findOrAdd(name);
    mSetting->mValue = value;
    mSetting->mMin = min;
    mSetting->mMax = max;
    mSetting->mLabels = labels;
    mSetting->mCallback = callback;
    if (flag > 0) {
        mSetting->mFlag = 0;
    }
}

// 0x801839F8
Setting* findSetting(const char* name)
{
    return getSettingRegistry().find(name);
}

// 0x80184180
Setting::Setting(const char* name)
: mName(name), mValue(0), mMin(0), mMax(0), mCallback(0), mLabels(0), mFlag(1)
{
}

// 0x801841AC
void Setting::setValue(int value)
{
    mValue = value;
    if (mCallback) {
        mCallback(value);
    }
}

// 0x801841E4
void Setting::setRange(int min, int max)
{
    mMin = min;
    mMax = max;
    if (mValue < min || mValue >= max) {
        setValue(min);
    }
}

// 0x80184238
void Setting::setLabels(const char** labels)
{
    mLabels = labels;
}

// 0x80184240
Setting& Setting::increment()
{
    int value = mValue + 1;
    setValue(value < mMax ? value : mMin);
    return *this;
}

// 0x801842A0
Setting& Setting::decrement()
{
    setValue(mValue > mMin ? mValue - 1 : mMax - 1);
    return *this;
}

// 0x80184304
int SettingHandle::getFlag() const
{
    return mSetting->mFlag;
}

// 0x80184310
int getSettingCount()
{
    return getSettingRegistry().mSettings.size();
}

// 0x801843AC
Setting* getSettingAt(int index)
{
    return getSettingRegistry().mSettings[index];
}
