#line 2 "c:/ad/jack/src/elem/mud/unk_80107440.cpp"
// The "Change level..." debug menu: one item per level in levellist.res. All names are
// placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include "elem/mud/unk_8010A5D0.h"
#include "elem/bent/unk_80191A1C.h"
#include "elem/unk_nodealloc.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('minf', 1, 8);
ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);

struct Struct_80107440_Path {
    Struct_80107440_Path() { unk0[0] = 0; }
    void fn_80107440_inline(const char* s)
    {
        if (s) {
            fn_80191BC0(unk0, s, sizeof(unk0));
        } else {
            unk0[0] = 0;
        }
    }

    char unk0[0x104];
};

// The level to load next: a movie scene, or a level and its start spot
struct Struct_80107440 {
    Struct_80107440_Path unk0;
    Struct_80107440_Path unk104;
    Struct_80107440_Path unk208;
};

struct Struct_803C020C_DC {
    char unk0[0x10];
    Struct_80107440* unk10;
};

struct Struct_803C020C {
    char unk0[0xDC];
    Struct_803C020C_DC* unkDC;
};

extern Struct_803C020C* lbl_803C020C;

void fn_801465C0(float a);
void fn_8013D1DC(const char* name);
class Class_8013EA5C;
inline void* fn_800F01D8(const char* name, Class_8013EA5C* a);  // a 'minf' resource (defined at the end)
void* fn_80170828(char* list, int type, char* from);     // the next entry of a type

// Chooses a level
void fn_80107440(Class_8010DED8* item)
{
    // NON-MATCHING: the file's code is right, but its last functions come out as the lookup's
    // copy, _._14Class_80107B24 and then _M_deallocate; the original instantiates _M_deallocate
    // one round earlier at the end of the file (before the vtable walk emits Class_80107B24's)
    const char* name = item->unk20.unk0;
    static Struct_80107440 lbl_8035A738;
    if (strncmp(name, "movies/scenes/", 14) == 0) {
        lbl_8035A738.unk0.fn_80107440_inline(name);
        lbl_8035A738.unk104.fn_80107440_inline(0);
        lbl_8035A738.unk208.fn_80107440_inline(0);
    } else {
        lbl_8035A738.unk0.unk0[0] = 0;
        lbl_8035A738.unk104.fn_80107440_inline(name);
        lbl_8035A738.unk208.fn_80107440_inline("startspot");
    }
    lbl_803C020C->unkDC->unk10 = &lbl_8035A738;
    Class_8010AC9C* root = item->fn_8010E4E0();
    root->unk170->fn_8010C294(Class_80107B24_Ref<Class_8010AC9C>(root));
}

class Class_80107980 : public Class_8010DED8 {
public:
    Class_80107980();
    virtual ~Class_80107980() {}
    virtual int fn_v07(int open);  // the key method
};

Class_80107980::Class_80107980()
{
    fn_8010AA38("Change level...");
    unk90 = 0;
    unk8C = fn_8010E3FC;
}

int Class_80107980::fn_v07(int open)
{
    if (open) {
        fn_801465C0(0.0f);
        fn_8013D1DC("levellist.res");
        char* list = (char*)fn_800F01D8("levellist", 0);
        if (list) {
            for (char* p = (char*)fn_80170828(list, 'levl', 0); p; p = (char*)fn_80170828(list, 'levl', p)) {
                Class_8010DED8* it = new Class_8010DED8((const char*)p + *(int*)p);
                it->unk8C = fn_80107440;
                it->unk90 = 0;
                fn_8010A660(it);
            }
        } else {
            fn_8010A660(new Class_8010DED8("Couldn't get level list resource."));
        }
    } else {
        fn_8010A5D0();
        fn_8010AA38("Change level...");
    }
    return open;
}

// Defined after its use, so fn_v07 keeps the call (to the first copy, game/unk_800EE050.cpp's) and
// this copy is emitted at the end of the file
void* fn_8013C9B0(const char* name, unsigned long tag, Class_8013EA5C* a);
inline void* fn_800F01D8(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'minf', a);
}

#include "elem/unk_static88.h"
