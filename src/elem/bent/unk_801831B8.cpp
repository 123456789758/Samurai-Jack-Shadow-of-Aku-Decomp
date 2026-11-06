#line 2 "c:/ad/jack/src/elem/bent/unk_801831B8.cpp"
// Named integer settings (value, range, change callback), kept sorted by name in one registry
// and reached through handles. All names are placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include <algorithm>
#include "elem/bent/unk_8018C6F0.h"

// Fixed-capacity array, constructed in place
template <class T, int N>
class Class_801831B8_Array {
public:
    Class_801831B8_Array() : unk320(unk0) {}
    ~Class_801831B8_Array() { fn_801831B8_inline(); }
    T* begin() { return unk0; }
    T* end() { return unk320; }
    int size() const { return unk320 - unk0; }
    T& operator[](int i) { return unk0[i]; }
    void push_back(const T& x)
    {
        new (&unk0[size()]) T(x);
        ++unk320;
    }
    void erase(T* first, T* last)
    {
        for (T* p = first; p != last; ++p) {
            p->~T();
        }
        std::copy(last, end(), first);  // its inline layers keep __tcf_0 from being deferred
        unk320 -= last - first;
    }
    void fn_801831B8_inline() { erase(begin(), end()); }  // clear

    union {
        T unk0[N];
        double unk0_align;  // the storage is 8-aligned (the 4 bytes after unk320 are padding)
    };
    T* unk320;
};

static inline bool fn_801831B8_inline2(const char* a, const char* b) { return strcmp(a, b) < 0; }

class Class_80184180 {
public:
    Class_80184180(const char* name);
    void fn_801841AC(int value);
    void fn_801841E4(int min, int max);
    void fn_80184238(const char** labels);
    Class_80184180& fn_80184240();  // next value, wrapping
    Class_80184180& fn_801842A0();  // previous value, wrapping

    const char* unk0;  // name
    int unk4;  // value
    int unk8;  // min
    int unkC;  // max (exclusive)
    void (*unk10)(int value);  // called on changes
    const char** unk14;  // value labels
    int unk18;
};

// Orders settings by name. The reference parameters and the helper give the sort functions the
// original's inlining (and register allocation in __introsort_loop).
struct Struct_801831B8_Less {
    bool operator()(Class_80184180* const& a, Class_80184180* const& b) const
    {
        return fn_801831B8_inline2(a->unk0, b->unk0);
    }
    bool operator()(const Class_80184180* a, const char* b) const { return strcmp(a->unk0, b) < 0; }
};

inline void* operator new(size_t size, Class_8018C6F0& alloc) throw()
{
    return alloc.fn_8018C768(size);
}

class Class_801831B8 {
public:
    Class_801831B8() { unk328.fn_8018C6F0_inline(0x15E0); }
    ~Class_801831B8() { fn_8018BA5C(unk328.unkC); }
    Class_80184180* fn_801839F8_inline(const char* name)  // find
    {
        Class_80184180** it = std::lower_bound(unk0.begin(), unk0.end(), name, Struct_801831B8_Less());
        if (it != unk0.end() && strcmp((*it)->unk0, name) == 0) {
            return *it;
        }
        return 0;
    }
    Class_80184180* fn_80183234_inline(const char* name)  // find or add
    {
        Class_80184180** it = std::lower_bound(unk0.begin(), unk0.end(), name, Struct_801831B8_Less());
        if (it != unk0.end() && strcmp((*it)->unk0, name) == 0) {
            return *it;
        }
        Class_80184180* entry = new (unk328) Class_80184180(name);
        unk0.push_back(entry);
        std::sort(unk0.begin(), unk0.end(), Struct_801831B8_Less());
        return entry;
    }

    Class_801831B8_Array<Class_80184180*, 200> unk0;
    Class_8018C6F0 unk328;
};

Class_801831B8& fn_801840F0()
{
    static Class_801831B8 lbl_80389268;
    return lbl_80389268;
}

// Handle to a setting
class Class_80183234 {
public:
    Class_80183234(const char* name);
    Class_80183234(const char* name, int value, int min, int max, void (*callback)(int));
    Class_80183234(const char* name, int value, int min, int max, int flag, void (*callback)(int));
    Class_80183234(const char* name, int value, int min, int max, const char** labels, void (*callback)(int));
    Class_80183234(const char* name, int value, int min, int max, const char** labels, int flag,
                   void (*callback)(int));
    int fn_80184304() const;

    Class_80184180* unk0;
};

Class_80183234::Class_80183234(const char* name)
{
    unk0 = fn_801840F0().fn_80183234_inline(name);
}

Class_80183234::Class_80183234(const char* name, int value, int min, int max, void (*callback)(int))
{
    unk0 = fn_801840F0().fn_80183234_inline(name);
    unk0->unk4 = value;
    unk0->unk8 = min;
    unk0->unkC = max;
    unk0->unk10 = callback;
}

Class_80183234::Class_80183234(const char* name, int value, int min, int max, int flag, void (*callback)(int))
{
    unk0 = fn_801840F0().fn_80183234_inline(name);
    unk0->unk4 = value;
    unk0->unk8 = min;
    unk0->unkC = max;
    unk0->unk10 = callback;
    if (flag > 0) {
        unk0->unk18 = 0;
    }
}

Class_80183234::Class_80183234(const char* name, int value, int min, int max, const char** labels,
                               void (*callback)(int))
{
    unk0 = fn_801840F0().fn_80183234_inline(name);
    unk0->unk4 = value;
    unk0->unk8 = min;
    unk0->unkC = max;
    unk0->unk14 = labels;
    unk0->unk10 = callback;
}

Class_80183234::Class_80183234(const char* name, int value, int min, int max, const char** labels, int flag,
                               void (*callback)(int))
{
    unk0 = fn_801840F0().fn_80183234_inline(name);
    unk0->unk4 = value;
    unk0->unk8 = min;
    unk0->unkC = max;
    unk0->unk14 = labels;
    unk0->unk10 = callback;
    if (flag > 0) {
        unk0->unk18 = 0;
    }
}

// The setting with this name, or 0
Class_80184180* fn_801839F8(const char* name)
{
    return fn_801840F0().fn_801839F8_inline(name);
}

Class_80184180::Class_80184180(const char* name)
: unk0(name), unk4(0), unk8(0), unkC(0), unk10(0), unk14(0), unk18(1)
{
}

void Class_80184180::fn_801841AC(int value)
{
    unk4 = value;
    if (unk10) {
        unk10(value);
    }
}

void Class_80184180::fn_801841E4(int min, int max)
{
    unk8 = min;
    unkC = max;
    if (unk4 < min || unk4 >= max) {
        fn_801841AC(min);
    }
}

void Class_80184180::fn_80184238(const char** labels)
{
    unk14 = labels;
}

Class_80184180& Class_80184180::fn_80184240()
{
    int value = unk4 + 1;
    fn_801841AC(value < unkC ? value : unk8);
    return *this;
}

Class_80184180& Class_80184180::fn_801842A0()
{
    fn_801841AC(unk4 > unk8 ? unk4 - 1 : unkC - 1);
    return *this;
}

int Class_80183234::fn_80184304() const
{
    return unk0->unk18;
}

int fn_80184310()  // number of settings
{
    return fn_801840F0().unk0.size();
}

Class_80184180* fn_801843AC(int i)
{
    return fn_801840F0().unk0[i];
}
