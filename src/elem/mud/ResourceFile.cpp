#line 2 "c:/ad/jack/src/elem/mud/ResourceFile.cpp"
// Resource files: they are loaded one at a time and asynchronously (header, data, audio, meta
// data), their pointers fixed up and their resources handed to the load hooks of their types.
// All names are placeholders except ResourceFile, ResourceLoadHook and the assert's nTypes and
// MAX_TYPES (from strings).
#include <new>
#include <string.h>
#include <algorithm>
#include "elem/bent/circular.h"
#include "elem/bent/packablepool.h"
#include "elem/bent/memdebug.h"
#include "elem/bent/debug.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('indx', 4, 8);

void fn_80191BC0(char* dst, const char* src, unsigned long n);  // strlcpy
void* fn_8014BEAC();  // audio memory
void fn_8014C0B0();
void fn_8014C614(int dst, const void* src, unsigned long n);  // copies to audio memory
void fn_8007B4C0();
int fn_801976B0();
void fn_80197864();
void fn_801974F0(const char* name, void* cb);  // opens a file
void fn_80197670(int fd, int offset, void* buf, unsigned long n, void* cb);  // reads
void fn_80196F34(int fd, void* cb);  // closes it
void* fn_80172548(unsigned long tag);  // a resource type
extern "C" unsigned long fn_8013C260(unsigned long x, unsigned long a);
extern "C" int fn_8013C274(int x, int align);

class Class_8013A414;

// A callback to a member of a resource file
class Class_8013B758 {
public:
    Class_8013B758(Class_8013A414* f, void (Class_8013A414::*fn)(int)) : unk4(f), unk8(fn) {}
    virtual void fn_8013B0B0(int n);

    Class_8013A414* unk4;
    void (Class_8013A414::*unk8)(int);
};

class Class_8013B730 {
public:
    Class_8013B730(Class_8013A414* f, void (Class_8013A414::*fn)()) : unk4(f), unk8(fn) {}
    virtual void fn_8013BDCC();

    Class_8013A414* unk4;
    void (Class_8013A414::*unk8)();
};

// What a resource type takes up
struct Struct_8013BE60 {
    Struct_8013BE60()
    {
        unk10 = 0;
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
    }

    unsigned long unk0;  // type
    int unk4;   // resources
    int unk8;   // bytes
    int unkC;   // auxiliary resources
    int unk10;  // auxiliary bytes
};

bool fn_8013BE80(const Struct_8013BE60& a, unsigned long type);

// What a resource file takes up
struct Struct_8013BE94 {
    enum { MAX_TYPES = 24 };
    Struct_8013BE94();
    Struct_8013BE60* fn_8013B1D8(unsigned long type, int make);
    void fn_8013BEE4(const Struct_8013BE94& o);

    int unk0;  // data size
    int unk4;  // audio size
    int unk8;
    int unkC;
    int unk10;
    int unk14;
    unsigned long unk18;  // nTypes
    Struct_8013BE60 unk1C[MAX_TYPES];
};

// A resource in the meta data
struct Struct_8013AD54 {
    unsigned long unk0;  // type
    unsigned long unk4;  // offset; bit 0 auxiliary
    unsigned long unk8;  // size
    int unkC;  // fixups
    int unk10;  // offset of the fixups
};

// The header of a resource file
struct Struct_8013B368 {
    unsigned long unk0;  // 'res\n'
    unsigned long unk4;  // version, architecture
    int unk8;   // offset of the data
    unsigned long unkC;   // data size
    int unk10;  // offset of the audio data
    unsigned long unk14;  // audio size
    unsigned long unk18;  // offset of the meta data in the data area
    int unk1C;  // offset of the meta data
    unsigned long unk20;  // meta data size
    unsigned long unk24;  // types
    unsigned long unk28[1][2];  // tag, version and alignment
};

class Class_8013B6EC {  // a resource file's base
public:
    virtual ~Class_8013B6EC() {}
};

class Class_8013A414 : public Class_8013B6EC {
public:
    Class_8013A414(const char* name, unsigned long flags, Class_8018D108* pool);
    virtual ~Class_8013A414();
    virtual int fn_8013B720();  // state: 0 loading, 1 failed, 2 loaded
    virtual const char* fn_8013B728();  // name
    virtual char* fn_8013B86C();  // data
    virtual Class_8018C5B0* fn_8013B8FC();
    virtual void fn_8013B904(int offset, void* buf, unsigned long n, void* cb);
    virtual void fn_8013AEF0(Struct_8013BE94* out);
    virtual void fn_8013A50C();  // releases it

    void fn_8013A884(int fd);
    void fn_8013A978(int n);
    void fn_8013AC28(int n);
    void fn_8013AD54(int n);
    void fn_8013B99C(int n);
    void fn_8013B9FC();
    void fn_8013BA8C();
    void fn_8013BB2C();
    void fn_8013BBDC(int n);
    void fn_8013BC94(int n);
    void fn_8013BD38(int n);
    void fn_8013BD78(const char* msg);

    Class_80182020 unk4;  // in the queue
    char unkC[0x104];  // name
    int unk110;
    int unk114;  // no audio
    int unk118;  // state
    Class_8018D108* unk11C;
    Class_8018C888_Block* unk120;
    Class_8018C5B0* unk124;
    int unk128;  // data size
    Class_8018C5B0* unk12C;  // data
    int unk130;
    Class_8018C5B0* unk134;  // resources
    int unk138;
    Class_8018C5B0* unk13C;  // meta data
    int unk140;
    void* unk144;  // audio
    int unk148;
    int unk14C;  // offset of the audio data
    int unk150;  // file
};

// Something that is told about a type's resources as they are loaded and unloaded
class Class_8013C0E0 {
public:
    Class_8013C0E0(unsigned long type);
    virtual ~Class_8013C0E0();
    virtual void fn_8013C170(void* data, unsigned long size) {}  // loaded
    virtual void fn_8013C174(void* data, unsigned long size) {}  // unloaded

    unsigned long unk0;
    Class_8013C0E0* unk4;
};

Struct_8013B368* lbl_803BF0FC = (Struct_8013B368*)0;  // the header being read
Class_8013A414* lbl_803BF100 = 0;  // the file being loaded
int lbl_803BF104 = 0;  // released while loading
char* lbl_803BF108 = 0;  // the audio staging area
int lbl_803BF10C = 0;
unsigned long lbl_803BF110 = 0;
int lbl_803BF114 = 0;
Class_8018D108* lbl_803BF118 = 0;  // the default pool
Class_8013C0E0* lbl_803BF11C = 0;  // the load hooks
static char lbl_8035B6C0[0x1000];  // the header
Class_80182020 lbl_803C01C4;  // files waiting to be loaded
extern void (*lbl_803C01CC)();  // runs while waiting
extern int lbl_803BF340;

static inline char* fn_8013A414_inline(Class_8018C5B0* b, int off)  // a block and an offset
{
    char* p = 0;
    if (b) {
        p = (char*)b->unk8;
    }
    return p + off;
}

void fn_8013B930(Class_8013A414* f);  // opens it

// Loads the next file in the queue
static inline void fn_8013A414_inline2()
{
    lbl_803BF100 = 0;
    if (lbl_803C01C4.empty()) {
        fn_8018BAD8(lbl_803BF108);
        lbl_803BF108 = 0;
    } else {
        Class_80182020* n = lbl_803C01C4.next;
        if (!n->empty()) {
            fn_80182258(n);
            lbl_803BF100 = 0;
            if (n) {
                lbl_803BF100 = (Class_8013A414*)((char*)n - 4);
            }
        } else {
            lbl_803BF100 = 0;
        }
        fn_8013B930(lbl_803BF100);
    }
}

Class_8013A414::~Class_8013A414()
{
    // NON-MATCHING: first draft
    if (!unk11C) {
        fn_8018BAD8(fn_8013A414_inline(unk12C, unk130));
    } else if (unk120) {
        unk11C->fn_8018CC58(unk120);
    }
    if (unk124 != unk120 && unk124) {
        delete unk124;
    }
    if (unk144) {
        fn_8014C0B0();
    }
}

void Class_8013A414::fn_8013A50C()
{
    // NON-MATCHING: first draft
    switch (unk118) {
    case 0:
        if (lbl_803BF100 == this) {
            lbl_803BF104 = 1;
            return;
        }
        fn_80182258(&unk4);
        break;
    case 2: {
        for (int i = 0; i < *(int*)fn_8013A414_inline(unk13C, unk140); i++) {
            int* m = (int*)fn_8013A414_inline(unk13C, unk140);
            Struct_8013AD54* e = (Struct_8013AD54*)((char*)m + m[1] + 4) + i;
            extern void fn_8013C1EC(unsigned long type, void* data, unsigned long size);
            fn_8013C1EC(e->unk0, fn_8013A414_inline(unk12C, unk130) + e->unk4, e->unk8);
        }
        unk124->fn_8018BF70(2);
        break;
    }
    }
    if (unk150 == -1) {
        delete this;
    } else {
        fn_80196F34(unk150, new Class_8013B758(this, &Class_8013A414::fn_8013BD38));
    }
}

Class_8013A414* fn_8013A698(const char* name, unsigned long flags, int wait, Class_8018D108* pool)
{
    // NON-MATCHING: first draft
    Class_8013A414* f = new Class_8013A414(name, flags, pool);
    fn_801821CC(&lbl_803C01C4, f ? &f->unk4 : 0);
    if (!lbl_803BF100) {
        fn_8013A414_inline2();
    }
    fn_8007B4C0();
    if (wait) {
        while (f->fn_8013B720() == 0) {
            int s = fn_801976B0();
            if (s != 5) {
                fn_8007B4C0();
            }
            while (s != 0) {
                lbl_803C01CC();
                fn_80197864();
                s = fn_801976B0();
            }
            fn_80197864();
        }
    }
    return f;
}

void Class_8013A414::fn_8013A884(int fd)
{
    // NON-MATCHING: first draft
    if (fd == -1) {
        unk118 = 1;
        fn_8013A414_inline2();
    } else {
        unk150 = fd;
        fn_80197670(fd, 0, lbl_8035B6C0, 0x1000, new Class_8013B758(this, &Class_8013A414::fn_8013A978));
    }
}

void Class_8013A414::fn_8013A978(int n)
{
    // NON-MATCHING: first draft
    if (n != 0x1000) {
        fn_8013BD78("premature EOF while reading header");
    }
    int data = fn_8013C260(lbl_803BF0FC->unkC, 0x20);
    int size = data + fn_8013C260(lbl_803BF0FC->unk20, 0x800);
    unk120 = 0;
    char* p;
    if (!unk11C) {
        p = (char*)fn_8018BA84(0x20, size);
    } else if (!unk110) {
        unk120 = unk11C->fn_8018CA40(size);
        p = 0;
        if (unk120) {
            p = (char*)unk120->unk8;
        }
    } else {
        p = unk11C->fn_8018CF24(size);
    }
    if (!p) {
        fn_8013BD78("couldn't allocate data area");
    }
    unk128 = size;
    if (!unk114 && lbl_803BF0FC->unk14) {
        unk144 = fn_8014BEAC();
        if (!unk144) {
            fn_8013BD78("couldn't allocate audio memory");
        }
        unk148 = lbl_803BF0FC->unk14;
    }
    if (!unk120) {
        unk124 = new Class_8018C5B0(p, size);
    } else {
        unk124 = unk120;
    }
    char* base = fn_8013A414_inline(unk120, 0);
    unk12C = unk120;
    unk130 = p - base;
    unk134 = unk120;
    unk138 = (p + lbl_803BF0FC->unk18) - fn_8013A414_inline(unk120, 0);
    unk13C = unk120;
    unk140 = (p + data) - fn_8013A414_inline(unk120, 0);
    fn_80197670(unk150, lbl_803BF0FC->unk8, fn_8013A414_inline(unk12C, unk130),
                fn_8013C260(lbl_803BF0FC->unkC, 0x800), new Class_8013B758(this, &Class_8013A414::fn_8013B99C));
}

void Class_8013A414::fn_8013AC28(int n)
{
    // NON-MATCHING: first draft
    unsigned long want = lbl_803BF110;
    if (want > 0x10000) {
        want = 0x10000;
    }
    if (n < (int)want) {
        fn_8013BD78("premature EOF while reading aux data");
    }
    fn_8014C614(lbl_803BF114, lbl_803BF108, fn_8013C274(want, 0x20));
    if ((int)lbl_803BF110 < n) {
        n = lbl_803BF110;
    }
    lbl_803BF110 -= n;
    lbl_803BF10C += n;
    lbl_803BF114 += n;
    if (lbl_803BF110 == 0) {
        fn_8013BB2C();
    } else {
        unsigned long m = lbl_803BF110;
        if (m > 0x10000) {
            m = 0x10000;
        }
        fn_80197670(unk150, lbl_803BF10C, lbl_803BF108, fn_8013C274(m, 0x800),
                    new Class_8013B758(this, &Class_8013A414::fn_8013AC28));
    }
}

void fn_8013B368(const char* name, const Struct_8013B368* h);
void fn_8013B500(const Struct_8013B368* h, int* meta, char* data, int audio);
void fn_8013C178(unsigned long type, void* data, unsigned long size);

void Class_8013A414::fn_8013AD54(int n)
{
    // NON-MATCHING: first draft
    unk118 = 2;
    unk124->fn_8018BE6C();
    fn_8013B368(unkC, lbl_803BF0FC);
    int audio = 0;
    if (unk144) {
        audio = ((int*)unk144)[5];
    }
    fn_8013B500(lbl_803BF0FC, (int*)fn_8013A414_inline(unk13C, unk140), fn_8013A414_inline(unk12C, unk130), audio);
    for (int i = 0; i < *(int*)fn_8013A414_inline(unk13C, unk140); i++) {
        int* m = (int*)fn_8013A414_inline(unk13C, unk140);
        Struct_8013AD54* e = (Struct_8013AD54*)((char*)m + m[1] + 4) + i;
        fn_8013C178(e->unk0, fn_8013A414_inline(unk12C, unk130) + e->unk4, e->unk8);
    }
    fn_8013A414_inline2();
}

void Class_8013A414::fn_8013AEF0(Struct_8013BE94* out)
{
    // NON-MATCHING: first draft
    if (out) {
        *out = Struct_8013BE94();
        if (fn_8013B720() == 2) {
            out->unk0 = unk128;
            out->unk4 = unk148;
            int* m = (int*)fn_8013A414_inline(unk13C, unk140);
            Struct_8013AD54* e = (Struct_8013AD54*)((char*)m + m[1] + 4);
            for (; e != (Struct_8013AD54*)((char*)m + m[1] + 4) + m[0]; e++) {
                Struct_8013BE60* t = out->fn_8013B1D8(e->unk0, 1);
                if (!(e->unk4 & 1)) {
                    t->unk4++;
                    t->unk8 += e->unk8;
                    out->unk8++;
                    out->unkC += e->unk8;
                } else {
                    t->unkC++;
                    t->unk10 += e->unk8;
                    out->unk10++;
                    out->unk14 += e->unk8;
                }
            }
        }
    }
}

void Class_8013B758::fn_8013B0B0(int n)
{
    // NON-MATCHING: first draft
    if (!lbl_803BF104) {
        (unk4->*unk8)(n);
    } else {
        Class_8013A414* f = unk4;
        lbl_803BF104 = 0;
        fn_8013A414_inline2();
        f->fn_8013A50C();
    }
    delete this;
}

Struct_8013BE60* Struct_8013BE94::fn_8013B1D8(unsigned long type, int make)
{
    // NON-MATCHING: first draft
    Struct_8013BE60* p = std::lower_bound(unk1C, unk1C + unk18, type, fn_8013BE80);
    if (p == unk1C + unk18 || p->unk0 != type) {
        if (!make) {
            return 0;
        }
        unsigned long& nTypes = unk18;
#line 707
        if (!(nTypes < MAX_TYPES) &&
            fn_801967E8("nTypes < MAX_TYPES", "Too many resource types defined - bump the constant!", __FILE__,
                        __LINE__) == 1) {
            OSPanic(__FILE__, __LINE__, "");
        }
        std::copy_backward(p, unk1C + unk18, unk1C + unk18 + 1);
        unk18++;
        *p = Struct_8013BE60();
        p->unk0 = type;
    }
    return p;
}

void fn_8013B368(const char* name, const Struct_8013B368* h)
{
    // NON-MATCHING: first draft
    if (h->unk0 != 0x7265730A) {
        fn_801969F4("Resource file \"%s\" appears to be corrupted", name);
    }
    if ((h->unk4 & 0xFFFF0000) != 0x07000000) {
        fn_801969F4("Mismatched resource file version in \"%s\", expected %d.%d but found %d.%d", name, 7, 0,
                    ((const unsigned char*)h)[4], ((const unsigned char*)h)[5]);
    }
    unsigned int arch = ((const unsigned char*)h)[6];
    if (arch != 3) {
        const char* names[4] = {"XBox", "PC", "PS2", "GameCube"};
        if (arch < 4) {
            fn_801969F4("Resource file \"%s\" is for the %s, but this is a %s", name, names[arch], names[3]);
        }
        fn_801969F4("Resource file \"%s\" is for a bogus architecture (%d)", name, arch);
    }
    for (unsigned int i = 0; i < h->unk24; i++) {
        const unsigned long* t = h->unk28[i];
        unsigned long* r = (unsigned long*)fn_80172548(t[0]);
        if (!r) {
            fn_8017260C(t[0], ((const unsigned short*)t)[2], ((const unsigned short*)t)[3]);
        } else {
            if (((const unsigned short*)t)[2] != r[1]) {
                fn_801969F4("Mismatched resource versions for '%.4s' in \"%s\": expected %d but found %d", t, name);
            }
            if (((const unsigned short*)t)[3] != r[2]) {
                fn_801969F4("Mismatched resource alignments for '%.4s' in \"%s\": expected %d but found %d", t, name);
            }
        }
    }
}

void fn_8013B500(const Struct_8013B368* h, int* meta, char* data, int audio)
{
    // NON-MATCHING: first draft
    for (int i = 0; i < meta[0]; i++) {
        Struct_8013AD54* e = (Struct_8013AD54*)((char*)meta + meta[1] + 4) + i;
        if (e->unkC) {
            if (e->unk4 & 1) {
                fn_801969F4("Can't resolve fixups in the auxilary resource section.");
            }
            char* base = data + e->unk4;
            const unsigned long* f = (const unsigned long*)((char*)&e->unk10 + e->unk10);
            for (int j = 0; j < e->unkC; j++) {
                unsigned long x = f[j];
                unsigned long off = x & 0x7FFFFFFC;
                if ((int)x < 0) {
                    switch (x & 3) {
                    case 1:
                        *(int*)(base + off) += audio;
                        break;
                    case 0:
                    case 2:
                        *(int*)(base + off) += (int)data;
                        break;
                    case 3:
                        fn_801969F4("Can't handle extern fixups yet.");
                    }
                } else {
                    switch (x & 3) {
                    case 1:
                        fn_801969F4("Can't handle relative fixups into the auxiliary section.");
                    case 3:
                        fn_801969F4("Can't handle extern fixups yet.");
                    }
                }
            }
        }
    }
}

int Class_8013A414::fn_8013B720()
{
    return unk118;
}

const char* Class_8013A414::fn_8013B728()
{
    return unkC;
}

Class_8013A414::Class_8013A414(const char* name, unsigned long flags, Class_8018D108* pool)
{
    // NON-MATCHING: first draft
    if (!name) {
        unkC[0] = 0;
    } else {
        fn_80191BC0(unkC, name, sizeof(unkC));
    }
    unk114 = flags >> 1 & 1;
    unk110 = flags & 1;
    unk118 = 0;
    if (!pool) {
        unk11C = lbl_803BF118;
    } else {
        unk11C = pool;
    }
    unk120 = 0;
    unk124 = 0;
    unk128 = 0;
    unk12C = 0;
    unk130 = 0;
    unk134 = 0;
    unk138 = 0;
    unk13C = 0;
    unk140 = 0;
    unk14C = 0;
    unk150 = -1;
    unk144 = 0;
    unk148 = 0;
}

char* Class_8013A414::fn_8013B86C()
{
    if (fn_8013B720() == 2 && unk124->unk0 != 3) {
        return fn_8013A414_inline(unk134, unk138);
    }
    return 0;
}

Class_8018C5B0* Class_8013A414::fn_8013B8FC()
{
    return unk124;
}

void Class_8013A414::fn_8013B904(int offset, void* buf, unsigned long n, void* cb)
{
    fn_80197670(unk150, unk14C + offset, buf, n, cb);
}

void fn_8013B930(Class_8013A414* f)
{
    fn_801974F0(f->unkC, new Class_8013B758(f, &Class_8013A414::fn_8013A884));
}

void Class_8013A414::fn_8013B99C(int n)
{
    // NON-MATCHING: first draft
    if ((unsigned long)n < lbl_803BF0FC->unkC) {
        fn_8013BD78("premature EOF while reading resources");
    } else if (!unk114 && lbl_803BF0FC->unk14) {
        fn_8013B9FC();
    } else {
        fn_8013BB2C();
    }
}

void Class_8013A414::fn_8013B9FC()
{
    // NON-MATCHING: first draft
    if (!lbl_803BF108) {
        lbl_803BF108 = (char*)fn_8018BA84(0x20, 0x10000);
        if (!lbl_803BF108) {
            fn_8013BD78("couldn't allocate aux data staging area");
        }
    }
    lbl_803BF114 = ((int*)unk144)[5];
    lbl_803BF110 = lbl_803BF0FC->unk14;
    lbl_803BF10C = lbl_803BF0FC->unk10;
    fn_8013BA8C();
}

void Class_8013A414::fn_8013BA8C()
{
    // NON-MATCHING: first draft
    unsigned long m = lbl_803BF110;
    if (m > 0x10000) {
        m = 0x10000;
    }
    fn_80197670(unk150, lbl_803BF10C, lbl_803BF108, fn_8013C274(m, 0x800),
                new Class_8013B758(this, &Class_8013A414::fn_8013AC28));
}

void Class_8013A414::fn_8013BB2C()
{
    // NON-MATCHING: first draft
    fn_80197670(unk150, lbl_803BF0FC->unk1C, fn_8013A414_inline(unk13C, unk140),
                fn_8013C260(lbl_803BF0FC->unk20, 0x800), new Class_8013B758(this, &Class_8013A414::fn_8013BBDC));
}

void Class_8013A414::fn_8013BBDC(int n)
{
    // NON-MATCHING: first draft
    if ((unsigned long)n < lbl_803BF0FC->unk20) {
        fn_8013BD78("premature EOF while reading meta data");
    }
    if (!unk114) {
        int fd = unk150;
        unk150 = -1;
        fn_80196F34(fd, new Class_8013B758(this, &Class_8013A414::fn_8013AD54));
    } else {
        unk14C = lbl_803BF0FC->unk10;
        fn_8013AD54(0);
    }
}

void Class_8013A414::fn_8013BC94(int n)
{
    fn_8013A414_inline2();
    fn_8013A50C();
}

void Class_8013A414::fn_8013BD38(int n)
{
    delete this;
}

void Class_8013A414::fn_8013BD78(const char* msg)
{
    lbl_803C01CC();
    fn_801969F4("load of \"%s\" failed: %s\n", fn_8013B728(), msg);
}

void Class_8013B730::fn_8013BDCC()
{
    (unk4->*unk8)();
    delete this;
}

bool fn_8013BE80(const Struct_8013BE60& a, unsigned long type)
{
    return a.unk0 < type;
}

Struct_8013BE94::Struct_8013BE94()
{
    unk18 = 0;
    unk0 = 0;
    unk4 = 0;
    unk8 = 0;
    unkC = 0;
    unk10 = 0;
    unk14 = 0;
}

void Struct_8013BE94::fn_8013BEE4(const Struct_8013BE94& o)
{
    // NON-MATCHING: first draft
    unk0 += o.unk0;
    unk4 += o.unk4;
    unk8 += o.unk8;
    unkC += o.unkC;
    unk10 += o.unk10;
    unk14 += o.unk14;
    for (unsigned int i = 0; i < o.unk18; i++) {
        const Struct_8013BE60& s = o.unk1C[i];
        Struct_8013BE60* t = fn_8013B1D8(s.unk0, 1);
        t->unk4 += s.unk4;
        t->unk8 += s.unk8;
        t->unkC += s.unkC;
        t->unk10 += s.unk10;
    }
}

void fn_8013BFE8(int a)
{
    lbl_803BF340 = a;
}

void fn_8013BFF0(int size, int count)
{
    lbl_803BF118 = Class_8018C888::make(size, count);
}

void fn_8013C014()
{
    if (lbl_803BF118) {
        delete lbl_803BF118;
    }
    lbl_803BF118 = 0;
}

void fn_8013C060()
{
    if (lbl_803BF118) {
        lbl_803BF118->fn_8018CD94();
    }
}

void fn_8013C0A0()
{
    if (lbl_803BF118) {
        lbl_803BF118->fn_8018D1AC();
    }
}

Class_8013C0E0::Class_8013C0E0(unsigned long type) : unk0(type), unk4(lbl_803BF11C)
{
    lbl_803BF11C = this;
}

Class_8013C0E0::~Class_8013C0E0()
{
    // NON-MATCHING: first draft
    Class_8013C0E0** p = &lbl_803BF11C;
    for (;;) {
        if (!*p) {
            fn_801969F4("Destroying a ResourceLoadHook that wasn't constructed?");
        }
        if (*p == this) {
            break;
        }
        p = &unk4;
    }
    *p = unk4;
}

void fn_8013C178(unsigned long type, void* data, unsigned long size)
{
    for (Class_8013C0E0* h = lbl_803BF11C; h; h = h->unk4) {
        if (h->unk0 == type) {
            h->fn_8013C170(data, size);
        }
    }
}

void fn_8013C1EC(unsigned long type, void* data, unsigned long size)
{
    for (Class_8013C0E0* h = lbl_803BF11C; h; h = h->unk4) {
        if (h->unk0 == type) {
            h->fn_8013C174(data, size);
        }
    }
}

extern "C" unsigned long fn_8013C260(unsigned long x, unsigned long a)
{
    return (x + a - 1) & -a;
}

extern "C" int fn_8013C274(int x, int align)
{
    return (x + align - 1) & -align;
}
