#line 2 "c:/ad/jack/src/elem/unk_801592AC.cpp"
// A set of models ('body') by id, each optionally attached to a bone of another one; the list is
// kept in an order where a model comes after the one it is attached to. Most functions pass a
// call on to one model or to all of them. All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80194800.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('bmsh', 0x12, 0x20);
ELEM_RESTYPE('body', 0x1B, 0x20);
ELEM_RESTYPE('banm', 0xF, 0x20);

class Class_80192DE8;
void fn_80191BC0(char* dst, const char* src, unsigned long size);  // strlcpy

// A bone's transform
struct Struct_800F40F0 {
    char unk0[0x70];
    int unk70;  // valid
};



// A model (elem/mud)
class Class_800F0A04 {
public:
    Class_800F0A04(void* res, Class_80192DE8* mgr);
    ~Class_800F0A04();
    int fn_800F0768(const char* name);  // a bone's index
    void fn_800F13A0(void* anim, int flags);
    void fn_800F1F80(float t, const Struct_800F40F0* parent);
    void fn_800F2A58();
    void fn_800F2F94(float a, float b, int x, int y, int z);
    void fn_800F40F0(int bone, Struct_800F40F0* out);
    void* fn_800F4A60(const char* name);  // a bone
    void fn_800F4E98(float t);
    void fn_800F4ED8(float t, int a);
    int fn_800F4F2C();
    void fn_800F4F40(float t);
    float fn_800F4F54();
    void fn_800F4F7C(float t);
    float fn_800F4FBC();
    float fn_800F4FF4();
    Vec fn_800F52B8(const char* name);  // a bone's position
    void fn_800F5384();
    void fn_800F53CC(int a, int b);

    char unk0[0x54];
    float unk54;
    Vec4 unk58;
    Vec4 unk68;
    char unk78[0x138];
};

struct Struct_801596AC : public Class_80182020 {
    Class_800F0A04 unk8;
    unsigned long unk1B8_31 : 1;  // mirrored
    unsigned long unk1B8 : 31;
    Struct_801596AC* unk1BC;  // the one it is attached to
    int unk1C0;  // id
    int unk1C4;  // the id of the one it is attached to, or -1
    char unk1C8[0x40];  // the bone it is attached to
    int unk208;  // its index
};

class Class_80159690 : public Class_8018BE6C_List {
public:
    Class_80159690(Class_80192DE8* mgr);
    ~Class_80159690();
    void fn_801592AC();  // reorders and reattaches the models
    Vec fn_80159430(const char* bone);
    void fn_801594D8(const Vec4& a, const Vec4& b);
    void fn_80159560(float t);
    int fn_801596AC(int id, void* res, int parent, const char* bone);
    int fn_80159770(int id);
    Struct_801596AC* fn_801597E4(int id);
    void* fn_80159804(const char* bone);
    float fn_8015987C(int id);
    float fn_801598B8(int id);
    int fn_801598F4(int id);
    void fn_8015992C(int id, void* anim, int flags);
    void fn_80159974(void* anim, int flags);
    void fn_801599E8(float t);
    void fn_80159A60(float t, int id);
    void fn_80159AA0(float t);
    void fn_80159B14(float t, int id);
    void fn_80159B54(float t);
    void fn_80159BC8(float t, int id);
    void fn_80159C08(float t);
    void fn_80159C7C(float s, int id);
    void fn_80159CD0(float s);
    void fn_80159D50(float s, int id);
    void fn_80159DA4(float s);
    void fn_80159E24(float v, int id);
    void fn_80159E5C(float v);
    void fn_80159EA0(int mirrored);
    void fn_80159EF4();
    void fn_80159F58(float a, float b, int x, int y, int z);
    void fn_80159FF4();
    void fn_8015A030(int id, int b);
    Class_800F0A04* fn_8015A12C(int id);
    const Class_800F0A04* fn_8015A160(int id) const;
    int fn_8015A194(int id);
    const char* fn_8015A1C8(int id);

    Class_80192DE8* unk8;
    int unkC;  // mirrored
};

Struct_801596AC* fn_801593E0(Class_8018BE6C_List* list, int id);  // defined at the end: the original doesn't inline it

void Class_80159690::fn_801592AC()
{
    // NON-MATCHING: first draft
    Class_80182020 tmp;
    if (next != this) {
        Class_80182020* first = next;
        fn_80182258(this);
        fn_80182234(tmp.prev, first);
    }
    while (tmp.next != &tmp) {
        Struct_801596AC* e;
        Class_80182020* n = tmp.next;
        if (n->empty()) {
            e = 0;
        } else {
            fn_80182258(n);
            e = static_cast<Struct_801596AC*>(n);
        }
        fn_801821CC(this, e);
        e->unk1BC = 0;
        while (e->unk1C4 != -1 && !e->unk1BC) {
            Struct_801596AC* p = fn_801597E4(e->unk1C4);
            if (p) {
                e->unk1BC = p;
                e->unk208 = p->unk8.fn_800F0768(e->unk1C8);
                break;
            }
            p = fn_801593E0((Class_8018BE6C_List*)&tmp, e->unk1C4);
            if (!p) {
                break;
            }
            e->unk1BC = p;
            e->unk208 = p->unk8.fn_800F0768(e->unk1C8);
            fn_801821CC(e, p);
            e = p;
        }
    }
}

Vec Class_80159690::fn_80159430(const char* bone)
{
    // NON-MATCHING: first draft
    for (Class_8018BE6C_It it = begin(); it != end(); ++it) {
        Struct_801596AC* e = static_cast<Struct_801596AC*>(&*it);
        if (e->unk8.fn_800F4A60(bone)) {
            return e->unk8.fn_800F52B8(bone);
        }
    }
    return Vec(0.0f, 0.0f, 0.0f);
}

void Class_80159690::fn_801594D8(const Vec4& a, const Vec4& b)
{
    // NON-MATCHING: first draft
    for (Class_8018BE6C_It it = begin(); it != end(); ++it) {
        Struct_801596AC* e = static_cast<Struct_801596AC*>(&*it);
        e->unk8.unk58 = a;
        e->unk8.unk68 = b;
    }
}

void Class_80159690::fn_80159560(float t)
{
    // NON-MATCHING: first draft
    for (Class_8018BE6C_It it = begin(); it != end(); ++it) {
        Struct_801596AC* e = static_cast<Struct_801596AC*>(&*it);
        const Struct_800F40F0* m = (const Struct_800F40F0*)&lbl_8038AE7C;
        Struct_800F40F0 b;
        if (e->unk1BC) {
            e->unk1BC->unk8.fn_800F40F0(e->unk208, &b);
            if (b.unk70) {
                m = &b;
            }
        }
        e->unk8.fn_800F1F80(t, m);
        e->unk8.fn_800F2A58();
    }
}

Class_80159690::Class_80159690(Class_80192DE8* mgr) : unk8(mgr), unkC(0) {}

int Class_80159690::fn_801596AC(int id, void* res, int parent, const char* bone)
{
    // NON-MATCHING: first draft
    fn_80159770(id);
    Struct_801596AC* e = (Struct_801596AC*)new char[sizeof(Struct_801596AC)];
    e->next = e;
    e->prev = e;
    new (&e->unk8) Class_800F0A04(res, unk8);
    e->unk1C0 = id;
    e->unk1C4 = parent;
    if (!bone) {
        e->unk1C8[0] = 0;
    } else {
        fn_80191BC0(e->unk1C8, bone, sizeof(e->unk1C8));
    }
    if (e) {
        e->unk1B8_31 = unkC;
        fn_801821CC(this, e);
        fn_801592AC();
    }
    return e != 0;
}

int Class_80159690::fn_80159770(int id)
{
    // NON-MATCHING: first draft
    Struct_801596AC* e = fn_801597E4(id);
    if (e) {
        e->unk8.~Class_800F0A04();
        e->prev->next = e->next;
        e->next->prev = e->prev;
        delete (char*)e;
        fn_801592AC();
    }
    return e != 0;
}

Struct_801596AC* Class_80159690::fn_801597E4(int id)
{
    return fn_801593E0(this, id);
}

void* Class_80159690::fn_80159804(const char* bone)
{
    // NON-MATCHING: first draft
    for (Class_8018BE6C_It it = begin(); it != end(); ++it) {
        void* b = static_cast<Struct_801596AC*>(&*it)->unk8.fn_800F4A60(bone);
        if (b) {
            return b;
        }
    }
    return 0;
}

float Class_80159690::fn_8015987C(int id)
{
    // NON-MATCHING: first draft
    Struct_801596AC* e = fn_801593E0(this, id);
    if (!e) {
        return 0.0f;
    }
    return e->unk8.fn_800F4F54();
}

float Class_80159690::fn_801598B8(int id)
{
    // NON-MATCHING: first draft
    Struct_801596AC* e = fn_801593E0(this, id);
    if (!e) {
        return 0.0f;
    }
    return e->unk8.fn_800F4FBC();
}

int Class_80159690::fn_801598F4(int id)
{
    // NON-MATCHING: first draft
    Struct_801596AC* e = fn_801593E0(this, id);
    if (!e) {
        return 0;
    }
    return e->unk8.fn_800F4F2C();
}

void Class_80159690::fn_8015992C(int id, void* anim, int flags)
{
    Struct_801596AC* e = fn_801593E0(this, id);
    if (e) {
        e->unk8.fn_800F13A0(anim, flags);
    }
}

void Class_80159690::fn_80159974(void* anim, int flags)
{
    for (Class_8018BE6C_It it = begin(); it != end(); ++it) {
        static_cast<Struct_801596AC*>(&*it)->unk8.fn_800F13A0(anim, flags);
    }
}

void Class_80159690::fn_801599E8(float t)
{
    for (Class_8018BE6C_It it = begin(); it != end(); ++it) {
        static_cast<Struct_801596AC*>(&*it)->unk8.fn_800F4ED8(t, 0);
    }
}

void Class_80159690::fn_80159A60(float t, int id)
{
    Struct_801596AC* e = fn_801593E0(this, id);
    if (e) {
        e->unk8.fn_800F4E98(t);
    }
}

void Class_80159690::fn_80159AA0(float t)
{
    for (Class_8018BE6C_It it = begin(); it != end(); ++it) {
        static_cast<Struct_801596AC*>(&*it)->unk8.fn_800F4E98(t);
    }
}

void Class_80159690::fn_80159B14(float t, int id)
{
    Struct_801596AC* e = fn_801593E0(this, id);
    if (e) {
        e->unk8.fn_800F4F40(t);
    }
}

void Class_80159690::fn_80159B54(float t)
{
    for (Class_8018BE6C_It it = begin(); it != end(); ++it) {
        static_cast<Struct_801596AC*>(&*it)->unk8.fn_800F4F40(t);
    }
}

void Class_80159690::fn_80159BC8(float t, int id)
{
    Struct_801596AC* e = fn_801593E0(this, id);
    if (e) {
        e->unk8.fn_800F4F7C(t);
    }
}

void Class_80159690::fn_80159C08(float t)
{
    for (Class_8018BE6C_It it = begin(); it != end(); ++it) {
        static_cast<Struct_801596AC*>(&*it)->unk8.fn_800F4F7C(t);
    }
}

void Class_80159690::fn_80159C7C(float s, int id)
{
    Struct_801596AC* e = fn_801593E0(this, id);
    if (e) {
        e->unk8.fn_800F4F40(s * e->unk8.fn_800F4FF4());
    }
}

void Class_80159690::fn_80159CD0(float s)
{
    for (Class_8018BE6C_It it = begin(); it != end(); ++it) {
        Struct_801596AC* e = static_cast<Struct_801596AC*>(&*it);
        e->unk8.fn_800F4F40(s * e->unk8.fn_800F4FF4());
    }
}

void Class_80159690::fn_80159D50(float s, int id)
{
    Struct_801596AC* e = fn_801593E0(this, id);
    if (e) {
        e->unk8.fn_800F4F7C(s * e->unk8.fn_800F4FF4());
    }
}

void Class_80159690::fn_80159DA4(float s)
{
    for (Class_8018BE6C_It it = begin(); it != end(); ++it) {
        Struct_801596AC* e = static_cast<Struct_801596AC*>(&*it);
        e->unk8.fn_800F4F7C(s * e->unk8.fn_800F4FF4());
    }
}

void Class_80159690::fn_80159E24(float v, int id)
{
    Struct_801596AC* e = fn_801593E0(this, id);
    if (e) {
        e->unk8.unk54 = v;
    }
}

void Class_80159690::fn_80159E5C(float v)
{
    for (Class_8018BE6C_It it = begin(); it != end(); ++it) {
        static_cast<Struct_801596AC*>(&*it)->unk8.unk54 = v;
    }
}

void Class_80159690::fn_80159EA0(int mirrored)
{
    // NON-MATCHING: first draft
    unkC = mirrored;
    for (Class_8018BE6C_It it = begin(); it != end(); ++it) {
        static_cast<Struct_801596AC*>(&*it)->unk1B8_31 = mirrored;
    }
}

void Class_80159690::fn_80159EF4()
{
    for (Class_8018BE6C_It it = begin(); it != end(); ++it) {
        static_cast<Struct_801596AC*>(&*it)->unk8.fn_800F5384();
    }
}

void Class_80159690::fn_80159F58(float a, float b, int x, int y, int z)
{
    // NON-MATCHING: first draft
    for (Class_8018BE6C_It it = begin(); it != end(); ++it) {
        static_cast<Struct_801596AC*>(&*it)->unk8.fn_800F2F94(a, b, x, y, z);
    }
}

void Class_80159690::fn_80159FF4()
{
    for (Class_8018BE6C_It it = begin(); it != end(); ++it) {
    }
}

void Class_80159690::fn_8015A030(int id, int b)
{
    Struct_801596AC* e = fn_801593E0(this, id);
    if (e) {
        e->unk8.fn_800F53CC(0, b);
    }
}

Class_80159690::~Class_80159690()
{
    while (next != this) {
        Struct_801596AC* e;
        Class_80182020* n = next;
        if (n->empty()) {
            e = 0;
        } else {
            fn_80182258(n);
            e = static_cast<Struct_801596AC*>(n);
        }
        if (e) {
            e->unk8.~Class_800F0A04();
            e->prev->next = e->next;
            e->next->prev = e->prev;
            delete (char*)e;
        }
    }
}

Class_800F0A04* Class_80159690::fn_8015A12C(int id)
{
    Struct_801596AC* e = fn_801593E0(this, id);
    Class_800F0A04* m = 0;
    if (e) {
        m = &e->unk8;
    }
    return m;
}

const Class_800F0A04* Class_80159690::fn_8015A160(int id) const
{
    Struct_801596AC* e = fn_801593E0((Class_8018BE6C_List*)this, id);
    const Class_800F0A04* m = 0;
    if (e) {
        m = &e->unk8;
    }
    return m;
}

int Class_80159690::fn_8015A194(int id)
{
    Struct_801596AC* e = fn_801593E0(this, id);
    int p = -1;
    if (e) {
        p = e->unk1C4;
    }
    return p;
}

const char* Class_80159690::fn_8015A1C8(int id)
{
    // NON-MATCHING: first draft
    Struct_801596AC* e = fn_801593E0(this, id);
    if (!e) {
        return "";
    }
    return e->unk1C8;
}

Struct_801596AC* fn_801593E0(Class_8018BE6C_List* list, int id)
{
    for (Class_8018BE6C_It it = list->begin(); it != list->end(); ++it) {
        if (static_cast<Struct_801596AC&>(*it).unk1C0 == id) {
            return static_cast<Struct_801596AC*>(&*it);
        }
    }
    return 0;
}
