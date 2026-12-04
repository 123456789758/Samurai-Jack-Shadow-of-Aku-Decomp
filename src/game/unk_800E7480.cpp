#line 2 "c:/ad/jack/src/game/unk_800E7480.cpp"
// The screen pictures (game/unk_800E7480.h). All names are placeholders (see CLAUDE.md).
// NON-MATCHING: 1 of 22 functions still differ (each has a note).
#include "elem/macros.h"
#include <new>
#include <list>
#include <math.h>
#include "elem/mud/configtable.h"
#include "elem/mud/resourcemanager.h"
#include "elem/twig/restype.h"
#include "elem/unk_8014B978.h"
#include "game/unk_800E7480.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);

void setImmediateMaterial(const Vec4& color, void* tex, float a, int b, int alpha);  // starts a 2D batch
void addRect(float x, float y, float w, float h);  // a textured rectangle
inline void* fn_800625BC(const char* name, ResourceSet* a);  // a texture (defined at the end)

std::list<Class_800E7D00*> lbl_803BFFCC;

void Class_800E7D00::fn_800E7CD8(float x, float y, Struct_80078F5C& p)
{
    fn_800E7E30(p.unk0, p.unk4);
}

Class_800E7D00::Class_800E7D00(float x, float y, float w, float h, const char* name, int a)
{
    unk8 = x;
    unkC = y;
    unk10 = w;
    unk14 = h;
    unk20 = a;
    unk18 = 0.0f;
    unk1C = 0.0f;
    unk0 = fn_800625BC(name, 0);
    unk4 = lbl_803BFFCC.end();
    fn_800E7654();
}

Class_800E7D00::~Class_800E7D00()
{
    fn_800E76D4();
}

int Class_800E7D00::fn_800E7DCC()
{
    return unk4 != lbl_803BFFCC.end();
}

void Class_800E7D00::fn_800E7DF8(const char* name)
{
    unk0 = fn_800625BC(name, 0);
}

void Class_800E7D00::fn_800E7E30(float x, float y)
{
    unk8 = x;
    unkC = y;
}

void Class_800E7D00::fn_800E7E3C(float x, float y)
{
    unk18 = x;
    unk1C = y;
}

void Class_800E7D00::fn_800E7E48(float w, float h)
{
    unk10 = w;
    unk14 = h;
}

void Class_800E7D00::fn_800E7E54()
{
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk0, 0.0f, 0xC0000, 0);
    addRect(fn_800E7840(unk8 - unk18, unk20), fn_800E7908(unkC - unk1C, unk20), unk10, unk14);
}

Class_800E7D00::Class_800E7D00(ConfigTable& t)
{
    unk8 = t.getInt("x", 0);
    unkC = t.getInt("y", 0);
    unk10 = t.getInt("w", 0);
    unk14 = t.getInt("h", 0);
    unk18 = 0;
    unk1C = 0;
    unk20 = t.getInt("origin", 0);
    unk0 = fn_800625BC(t.getString("texturename", 0), 0);
    unk4 = lbl_803BFFCC.end();
    fn_800E7654();
}

void Class_800E7D00::fn_800E7654()
{
    if (unk4 == lbl_803BFFCC.end()) {
        lbl_803BFFCC.push_back(this);
        unk4 = lbl_803BFFCC.end();
        --unk4;
    }
}

void Class_800E7D00::fn_800E76D4()
{
    if (unk4 != lbl_803BFFCC.end()) {
        lbl_803BFFCC.erase(unk4);
        unk4 = lbl_803BFFCC.end();
    }
}

void fn_800E7750()
{
    // NON-MATCHING: sched1's interblock scheduling moves the inlined draw's argument setups
    // (r3, r5, r6) from the loop body into the loop test block; the original keeps them in the
    // body. The loop is a haifa region here (74 insns and notes, the limit is 100); in the
    // original it apparently wasn't, and its body's insn order differs slightly as well (with
    // -fno-sched-interblock ours sets r3 first), so its inline structure was different.
    std::list<Class_800E7D00*>::iterator it;
    for (it = lbl_803BFFCC.begin(); it != lbl_803BFFCC.end(); ++it) {
        (*it)->fn_800E7E54();
    }
}

float fn_800E7840(float x, int origin)
{
    Size2D s = getScreenSize();
    switch ((unsigned int)(origin & 0xF)) {
    case 1:
        return x + (int)floor(s.mWidth * -0.49f + 0.5);
    case 0:
    default:
        return x;
    case 2:
        return x + (int)floor(s.mWidth * 0.49f + 0.5);
    }
}

float fn_800E7908(float y, int origin)
{
    Size2D s = getScreenSize();
    switch ((unsigned int)(origin & 0xF0)) {
    case 0x10:
        return y + (int)floor(s.mHeight * -0.49f + 0.5);
    case 0:
    default:
        return y;
    case 0x20:
        return y + (int)floor(s.mHeight * 0.49f + 0.5);
    }
}

inline void* fn_800625BC(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), a);
}

#include "elem/unk_static88.h"
