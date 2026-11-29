#ifndef ELEM_MUD_RENDERER_H
#define ELEM_MUD_RENDERER_H
#pragma interface
// The renderer (elem/mud/Renderer.cpp): it gathers the visible renderables into lists, sorts them
// by material or depth and draws them, with the sky and the fog. All names are placeholders (see
// CLAUDE.md).
#include <vector>
#include <algorithm>
#include "elem/mud/unk_80132524.h"
#include "elem/mud/unk_801362A4.h"
#include "elem/unk_80183234.h"
#include "elem/mud/unk_80133D28.h"
#include "elem/mud/unk_800FB90C.h"

class Class_80133C4C;

// Fog settings
struct Struct_801360DC {
    int unk0;
    float unk4;  // start
    float unk8;  // end
    Vec4 unkC;  // color
};

struct Struct_8013601C {  // farthest first
    bool operator()(const Struct_80133D28& a, const Struct_80133D28& b) const { return a.unk8 > b.unk8; }
};

struct Struct_80136034 {  // by material
    bool operator()(const Struct_80133D28& a, const Struct_80133D28& b) const { return a.unk4 > b.unk4; }
};

class Class_80133C4C {
public:
    Class_80133C4C();
    void fn_80133D28(unsigned long mask, Vec_80133D28& items);  // draws
    void initializeRenderer(const Struct_80133F68* level, void* a);  // sets it up (the name is __FUNCTION__'s)
    void fn_801341B4(Struct_80133D28* begin, Struct_80133D28* end);  // sorts by planes
    void fn_80134530();  // draws the frame
    void fn_80134678(void* a);  // gathers what is visible
    void fn_801347B4(void* a, const Vec* eye);  // draws the sky's contents
    void fn_801348B0();  // draws the sky
    void fn_80135F48();  // shuts it down
    void fn_80135FF8();
    void fn_8013604C(Vec_80133D28& v);
    void fn_801360A4(Vec_80133D28& v);
    void fn_801360DC(const Struct_801360DC& fog);

    unsigned long unk0;  // frame
    int unk4;  // sectors
    int unk8;
    int unkC;  // the sky clears the screen
    Class_8013830C* unk10;
    Vec unk14;   // the eye
    Vec4 unk20;  // clear color
    char unk30[0x4];
    float unk34;  // fog start
    float unk38;  // fog end
    Vec4 unk3C;  // fog color
    char unk4C[0x14];
    void* unk60;  // the scene
    Vec unk64;  // ambient color
    Struct_800FB90C unk70;  // the sky's cell
    Vec_80133D28 unk74;  // sky, opaque
    Vec_80133D28 unk84;  // sky, transparent
    Vec_80133D28 unk94;  // opaque
    Vec_80133D28 unkA4;  // transparent
};

void fn_800F6EF4(void* scene, int flags);  // deletes it
void fn_800F7428(void* scene);
void* fn_8013C9B0(void* m, unsigned long type, const char* name);

inline void Class_80133C4C::fn_80135F48()
{
    unk70.fn_800FB868_inline2(0xFFFF);
    if (unk10) {
        delete[] unk10;
        unk10 = 0;
    }
    unk4 = 0;
    if (unk60) {
        fn_800F6EF4(unk60, 3);
    }
    unk60 = 0;
}

inline void Class_80133C4C::fn_80135FF8()
{
    fn_800F7428(unk60);
}

extern Class_80183234 lbl_803C0184;  // old style sorting

inline void Class_80133C4C::fn_8013604C(Vec_80133D28& v)
{
    if (!lbl_803C0184.fn_80183234_inline()) {
        fn_801341B4(v.begin(), v.end());
    } else {
        std::sort(v.begin(), v.end(), Struct_8013601C());
    }
}

inline void Class_80133C4C::fn_801360A4(Vec_80133D28& v)
{
    std::sort(v.begin(), v.end(), Struct_80136034());
}

inline void Class_80133C4C::fn_801360DC(const Struct_801360DC& fog)
{
    unk34 = fog.unk4 > fog.unk8 ? fog.unk8 : fog.unk4;
    unk38 = fog.unk8;
    unk3C = fog.unkC;
}

inline void* fn_8013612C(void* m, const char* name)
{
    return fn_8013C9B0(m, 'surf', name);
}

#endif
