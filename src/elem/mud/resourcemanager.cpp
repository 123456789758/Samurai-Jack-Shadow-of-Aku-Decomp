#line 2 "c:/ad/jack/src/elem/mud/resourcemanager.cpp"
// The resource manager: sets of loaded resource files (one of them permanent), finding resources
// by name and type in them, and switching the permanent set to a new list of files, whose old
// files are unloaded once nothing uses their memory. All names are placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include <vector>
#include <list>
#include <set>
#include <algorithm>
#include "elem/bent/packablepool.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/bent/unk_80180B00.h"
#include "elem/bent/debug.h"
#include "elem/mud/resourcemanager.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"

ELEM_RESTYPE('indx', 4, 8);

int fn_801976B0();
void fn_80197864();
struct Struct_8016F43C;
void* fn_8016F43C(const Struct_8016F43C* index, const char* name);
extern Class_8018D108* lbl_803BF118;  // the default pool
extern void (*lbl_803C01CC)();

class Class_8013A414 {  // a resource file (elem/mud/ResourceFile.cpp)
public:
    virtual ~Class_8013A414();
    virtual int fn_8013B720();
    virtual const char* fn_8013B728();
    virtual char* fn_8013B86C();
    virtual Class_8018C5B0* fn_8013B8FC();
    virtual void fn_8013B904(int offset, void* buf, unsigned long n, void* cb);
    virtual void fn_8013AEF0(void* out);
    virtual void fn_8013A50C();
};

Class_8013A414* fn_8013A698(const char* name, unsigned long flags, int wait, Class_8018D108* pool);

// A file of a set
struct Struct_8013C620 {
    Struct_8013C620(Class_8013A414* f, const Class_8013E05C_Name& name, int permanent, int searchable)
        : unk0(f), unk4(name), unk108(permanent), unk10C(searchable)
    {
    }
    const char* fn_8013EE94() const;  // its name

    Class_8013A414* unk0;
    Class_8013E05C_Name unk4;
    int unk108;  // permanent
    int unk10C;  // searched
};

bool operator==(const Struct_8013C620& e, Class_8013A414* f)
{
    return e.unk0 == f;
}

bool operator==(const Struct_8013C620& e, const char* name)
{
    return strcmp(e.unk4.unk0, name) == 0;
}

// A set of resource files
class Class_8013EA5C {
public:
    Class_8013EA5C(int size, int count);
    Class_8013EA5C(Class_8018D108* pool);
    Class_8013EA5C(const Class_8013EA5C& o);
    ~Class_8013EA5C();
    Class_8013A414* load(const char* name, int permanent, int wait);  // loads a file (the name is __FUNCTION__'s)
    void fn_8013C924();  // unloads them all
    Struct_8013C620* fn_8013EAF4(Class_8013A414* f);
    Struct_8013C620* fn_8013EB44(const char* name);
    void fn_8013EB94(const char* name);  // unloads a file
    void fn_8013EC04(Class_8013A414* f);
    void fn_8013EC74(Struct_8013C620* e);
    void fn_8013ED70(Struct_8013C620* b, Struct_8013C620* e, int release);
    void fn_8013EECC(int on);
    void fn_8013EF20(const char* name, int on);
    Struct_8013C620* fn_8013EF8C();  // the first file
    Struct_8013C620* fn_8013EF94();  // the end

    Class_8018D108* unk0;
    std::vector<Struct_8013C620> unk4;
    int unk14;  // searched
    int unk18;  // owns the pool
};

// Runs the manager's update
class Class_8013F0AC : public Class_80191558 {
public:
    Class_8013F0AC();
    virtual void fn_801916B8();
};

std::list<Class_8013EA5C> lbl_803C01D4;  // the sets
std::list<Class_8013A414*> lbl_803C01DC;  // files waiting to be unloaded
Set_8035C6C0 lbl_8035C6C0;  // files waiting to be loaded
Class_8013F0AC lbl_8035C6D0;
Class_8013EA5C* lbl_803BF120 = 0;  // the permanent set

static inline Class_8013EA5C* fn_8013EF9C_inline()
{
    extern Class_8013EA5C* fn_8013C40C(Class_8018D108* pool);
    if (!lbl_803BF120) {
        lbl_803BF120 = fn_8013C40C(lbl_803BF118);
    }
    return lbl_803BF120;
}

Class_8013EA5C* fn_8013C36C(int size, int count)
{
    Class_8013EA5C s(size, count);
    lbl_803C01D4.push_back(s);
    s.unk18 = 0;  // the list's copy owns the pool now
    return &lbl_803C01D4.back();
}

Class_8013EA5C* fn_8013C40C(Class_8018D108* pool)
{
    Class_8013EA5C s(pool);
    lbl_803C01D4.push_back(s);
    return &lbl_803C01D4.back();
}

void fn_8013C4A0(Class_8013EA5C* s)
{
    std::list<Class_8013EA5C>::iterator it;
    for (it = lbl_803C01D4.begin(); it != lbl_803C01D4.end(); ++it) {
        if (&*it == s) {
            lbl_803C01D4.erase(it);
            return;
        }
    }
}

Class_8013EA5C::~Class_8013EA5C()
{
    fn_8013C924();
    if (unk18 && unk0) {
        delete unk0;
    }
}

Class_8013A414* Class_8013EA5C::load(const char* name, int permanent, int wait)
{
    // NON-MATCHING: 27 of 193 instructions differ (ours has 1 fewer), starting before the call to
    // __14Class_80181E2CPCciT1.
#line 209
    ELEM_SCOPE();
    unsigned long p;
    if (permanent) {
        p = 1;
    } else {
        p = 0;
    }
    Class_8013A414* f = fn_8013A698(name, p, wait, unk0);
    unk4.push_back(Struct_8013C620(f, name, permanent, unk14));
    return f;
}

void Class_8013EA5C::fn_8013C924()
{
    for (Struct_8013C620* e = fn_8013EF8C(); e != fn_8013EF94(); e++) {
        e->unk0->fn_8013A50C();
    }
    unk4.clear();
}

void* fn_8013EFD4(const char* name, unsigned long type, Class_8013A414* f);

void* fn_8013C9B0(const char* name, unsigned long type, Class_8013EA5C* s)
{
    if (name && *name) {
        if (s) {
            if (s->unk14) {
            for (Struct_8013C620* e = s->unk4.begin(); e != s->unk4.end(); e++) {
                void* r;
                if (e->unk10C && (r = fn_8013EFD4(name, type, e->unk0)) != 0) {
                    return r;
                }
            }
            return 0;
        }
        } else {
            std::list<Class_8013EA5C>::iterator it;
            for (it = lbl_803C01D4.begin(); it != lbl_803C01D4.end(); ++it) {
                if ((*it).unk14) {
                    for (Struct_8013C620* e = (*it).unk4.begin(); e != (*it).unk4.end(); e++) {
                        void* r;
                        if (e->unk10C && (r = fn_8013EFD4(name, type, e->unk0)) != 0) {
                            return r;
                        }
                    }
                }
            }
        }
    }
    return 0;
}

void fn_8013CAF0()
{
    std::list<Class_8013A414*>::iterator next;
    std::list<Class_8013A414*>::iterator it = lbl_803C01DC.begin();
    while (it != lbl_803C01DC.end()) {
        next = it;
        ++next;
        Class_8013A414* f = *it;
        if (f->fn_8013B8FC()->fn_8018BF70(1)) {
            f->fn_8013A50C();
            lbl_803C01DC.erase(it);
        }
        it = next;
    }
    if (!lbl_803C01DC.empty()) {
        lbl_8035C6D0.fn_80191558_inline6();
    } else {
        if (lbl_8035C6C0.size()) {
            fn_8013C060();
            Class_8013EA5C* p = fn_8013EF9C_inline();
            for (Set_8035C6C0::iterator n = lbl_8035C6C0.begin(); n != lbl_8035C6C0.end(); ++n) {
                p->load((*n).unk0, 0, 0);
            }
            lbl_8035C6C0.clear();
        }
    }
}

int fn_8013D0B8(Class_8013EA5C* s);

// Queues the files that aren't in the new list for unloading
struct Struct_8013D6E8 {
    Struct_8013D6E8(const Set_8035C6C0& names) {
        unk0 = &names;}
    bool operator()(Struct_8013C620& e) const
    {
        if (e.unk108 != 0 || unk0->find(e.unk4) != unk0->end()) {
            return false;
        }
        lbl_803C01DC.push_back(e.unk0);
        e.unk0 = 0;
        return true;
    }

    const Set_8035C6C0* unk0;
};

void fn_8013CCDC(const Set_8035C6C0& names, int wait)
{
    // NON-MATCHING: ours calls Class_8013EA5C::fn_8013EF94 where the original inlines it; the
    // original's stack frame is 0x8 bytes smaller; 46 of 199 instructions differ (ours has 1 more),
    // starting before the call to fn_8013C40C.
    Class_8013EA5C* p = fn_8013EF9C_inline();
    Struct_8013C620* end = std::remove_if(p->unk4.begin(), p->unk4.end(), Struct_8013D6E8(names));
    p->unk4.erase(end, p->unk4.end());
    Set_8035C6C0::iterator hint = lbl_8035C6C0.end();
    for (Set_8035C6C0::const_iterator n = names.begin(); n != names.end(); ++n) {
        const char* s = (*n).unk0;
        if (std::find(p->fn_8013EF8C(), p->fn_8013EF94(), s) == p->fn_8013EF94()) {
            hint = lbl_8035C6C0.insert(hint, *n);
        }
    }
    fn_8013CAF0();
    if (wait) {
        while (fn_8013D0B8(0)) {
            if (fn_801976B0() == 5) {
                lbl_803C01CC();
                fn_801969F4("fatal error while loading resource file set.");
            }
            fn_80197864();
        }
    }
}

void fn_8013CFF4(Set_8035C6C0& out)
{
    Class_8013EA5C* p = fn_8013EF9C_inline();
    out.clear();
    for (Struct_8013C620* e = p->unk4.begin(); e != p->unk4.end(); e++) {
        out.insert(out.end(), e->unk4);
    }
}

int fn_8013D0B8(Class_8013EA5C* s)
{
    if (s) {
        for (Struct_8013C620* e = s->unk4.begin(); e != s->unk4.end(); e++) {
            if (!e->unk0->fn_8013B720()) {
                return 1;
            }
        }
    } else {
        if (!lbl_803C01DC.empty()) {
            return 1;
        }
        std::list<Class_8013EA5C>::iterator it;
        for (it = lbl_803C01D4.begin(); it != lbl_803C01D4.end(); ++it) {
            for (Struct_8013C620* e = (*it).unk4.begin(); e != (*it).unk4.end(); e++) {
                if (!e->unk0->fn_8013B720()) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

void fn_8013D1DC(const char* name)
{
    Set_8035C6C0 names;
    fn_8013CFF4(names);
    names.insert(Class_8013E05C_Name(name));
    fn_8013CCDC(names, 1);
}

Class_8013EA5C::Class_8013EA5C(const Class_8013EA5C& o) : unk0(o.unk0), unk4(o.unk4), unk14(o.unk14), unk18(o.unk18)
{
}

std::list<Class_8013EA5C>::iterator fn_8013EA38()
{
    return lbl_803C01D4.begin();
}

std::list<Class_8013EA5C>::iterator fn_8013EA4C()
{
    return lbl_803C01D4.end();
}

Class_8013EA5C::Class_8013EA5C(int size, int count) : unk0(0), unk18(1), unk14(1)
{
    unk0 = Class_8018C888::make(size, count);
}

Class_8013EA5C::Class_8013EA5C(Class_8018D108* pool) : unk0(pool), unk14(1), unk18(0)
{
}

Struct_8013C620* Class_8013EA5C::fn_8013EAF4(Class_8013A414* f)
{
    Class_8013A414* const& k = f;
    return std::find(fn_8013EF8C(), fn_8013EF94(), k);
}

Struct_8013C620* Class_8013EA5C::fn_8013EB44(const char* name)
{
    const char* const& k = name;
    return std::find(fn_8013EF8C(), fn_8013EF94(), k);
}

void Class_8013EA5C::fn_8013EB94(const char* name)
{
    const char* const& k = name;
    Struct_8013C620* e = std::find(fn_8013EF8C(), fn_8013EF94(), k);
    if (e != fn_8013EF94()) {
        fn_8013EC74(e);
    }
}

void Class_8013EA5C::fn_8013EC04(Class_8013A414* f)
{
    Class_8013A414* const& k = f;
    Struct_8013C620* e = std::find(fn_8013EF8C(), fn_8013EF94(), k);
    if (e != fn_8013EF94()) {
        fn_8013EC74(e);
    }
}

void Class_8013EA5C::fn_8013EC74(Struct_8013C620* e)
{
    e->unk0->fn_8013A50C();
    unk4.erase(e);
}

void Class_8013EA5C::fn_8013ED70(Struct_8013C620* b, Struct_8013C620* e, int release)
{
    if (release) {
        for (Struct_8013C620* p = b; p != e; p++) {
            p->unk0->fn_8013A50C();
        }
    }
    unk4.erase(b, e);
}

const char* Struct_8013C620::fn_8013EE94() const
{
    return unk0->fn_8013B728();
}

void Class_8013EA5C::fn_8013EECC(int on)
{
    for (Struct_8013C620* e = fn_8013EF8C(); e != fn_8013EF94(); e++) {
        e->unk10C = on;
    }
    unk14 = on;
}

void Class_8013EA5C::fn_8013EF20(const char* name, int on)
{
    const char* const& k = name;
    Struct_8013C620* e = std::find(fn_8013EF8C(), fn_8013EF94(), k);
    if (e != fn_8013EF94()) {
        e->unk10C = on;
    }
}

Struct_8013C620* Class_8013EA5C::fn_8013EF8C()
{
    return unk4.begin();
}

Struct_8013C620* Class_8013EA5C::fn_8013EF94()
{
    return unk4.end();
}

Class_8013EA5C* fn_8013EF9C()
{
    return fn_8013EF9C_inline();
}

static inline char* fn_8013EFD4_rel(int* p)  // a self-relative offset
{
    return (char*)p + *p;
}

// 1 is the null offset
static inline char* fn_8013EFD4_rel1(int* p)
{
    return *p == 1 ? 0 : fn_8013EFD4_rel(p);
}

void* fn_8013EFD4(const char* name, unsigned long type, Class_8013A414* f)
{
    if (f->fn_8013B720() == 2) {
        char* d = f->fn_8013B86C();
        if (!d) {
            return 0;
        }
        int* r = (int*)fn_8016F43C((const Struct_8016F43C*)d, name);
        if (r && (unsigned long)r[1] == type) {
            return fn_8013EFD4_rel1(&r[2]);
        }
    }
    return 0;
}

Class_8013F0AC::Class_8013F0AC() : Class_80191558(fn_80192DE8(), 9)
{
}

void Class_8013F0AC::fn_801916B8()
{
    fn_8013CAF0();
}

void fn_8013F118(const char* name, int wait)
{
    // NON-MATCHING: the original calls Class_8013EA5C::fn_8013EF8C, Class_8013EA5C::fn_8013EF94
    // where ours inlines it; the original's stack frame is 0x8 bytes larger; 23 of 42 instructions
    // differ (ours has 6 fewer), starting before the call to fn_8013C40C.
    Class_8013EA5C* p = fn_8013EF9C_inline();
    if (std::find(p->fn_8013EF8C(), p->fn_8013EF94(), name) != p->unk4.end()) {
        fn_801969F4("Can't permanently load a file that is already loaded: %s", name);
    }
    p->load(name, 1, wait);
}

void fn_8013F1C0(void (*f)())
{
    lbl_803C01CC = f;
}

#include "elem/unk_static48.h"
