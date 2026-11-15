#line 2 "c:/ad/jack/src/elem/unk_8015D6A8.cpp"
// Video modes: a table of the TV modes and a description of the current one (its frame buffer
// size, whether it's progressive or letterboxed). All names are placeholders (see CLAUDE.md).
#include <new>

extern "C" unsigned long VIGetTvFormat();
extern "C" unsigned long VIGetDTVStatus();

struct Struct_8015D6A8_Mode {
    int unk0;   // id
    int unk4;   // width
    int unk8;   // height
    int unkC;   // letterboxed height
    float unk10;
    float unk14;
    float unk18;  // the same, progressive
    float unk1C;
    int unk20;
    int unk24;  // progressive
    int unk28;  // letterboxed
    int unk2C;
};

Struct_8015D6A8_Mode lbl_802B1278 = {0, 640, 480, 360, 1920.0f, 1920.0f, 5760.0f, 7680.0f, 1, 0, 0, 1};
Struct_8015D6A8_Mode lbl_802B12A8 = {1, 640, 480, 360, 1920.0f, 1920.0f, 5760.0f, 7680.0f, 1, 0, 0, 1};
Struct_8015D6A8_Mode lbl_802B12D8 = {2, 640, 528, 432, 1920.0f, 2304.0f, 5760.0f, 9216.0f, 1, 0, 0, 1};
Struct_8015D6A8_Mode lbl_802B1308 = {3, 640, 480, 360, 1920.0f, 1920.0f, 5760.0f, 7680.0f, 1, 0, 0, 1};
Struct_8015D6A8_Mode lbl_802B1338 = {4, 640, 480, 360, 1920.0f, 1920.0f, 5760.0f, 7680.0f, 1, 0, 0, 1};
Struct_8015D6A8_Mode lbl_802B1368 = {5, 640, 480, 360, 1920.0f, 1920.0f, 5760.0f, 7680.0f, 1, 0, 0, 1};
Struct_8015D6A8_Mode lbl_802B1398 = {6, 640, 480, 360, 1920.0f, 1920.0f, 5760.0f, 7680.0f, 1, 0, 0, 1};
Struct_8015D6A8_Mode lbl_802B13C8 = {6, 640, 480, 360, 1920.0f, 1920.0f, 5760.0f, 7680.0f, 0, 1, 0, 1};
Struct_8015D6A8_Mode lbl_802B13F8 = {7, 480, 272, 272, 4320.0f, 4352.0f, 4320.0f, 4352.0f, 0, 0, 0, 1};

// The current mode
struct Struct_8015D6A8 {
    const Struct_8015D6A8_Mode* unk0;
    int unk4;   // width
    int unk8;   // height
    int unkC;   // letterboxed height
    int unk10;
    int unk14;
    int unk18;  // the height used
    float unk1C;
    float unk20;
    int unk24;  // progressive
    int unk28;  // letterboxed
    int unk2C;
    int unk30;
};

int fn_8015D6A8(Struct_8015D6A8* v, int mode)
{
    // NON-MATCHING: first draft
    if (mode == 0) {
        unsigned long f = VIGetTvFormat();
        mode = 1;
        if (f != 1) {
            if (f != 0) {
            if (f != 2) {
                if (f == 5) {
                mode = 6;
            }
            } else {
                mode = 5;
            }
        }
        } else {
            mode = 3;
        }
    }
    switch (mode) {
    case 1:
        v->unk0 = &lbl_802B1278;
        break;
    case 2:
        v->unk0 = &lbl_802B12A8;
        break;
    case 3:
        v->unk0 = &lbl_802B12D8;
        break;
    case 4:
        v->unk0 = &lbl_802B1308;
        break;
    case 5:
        v->unk0 = &lbl_802B1338;
        break;
    case 6:
        v->unk0 = &lbl_802B1368;
        break;
    case 7:
        v->unk0 = &lbl_802B1398;
        break;
    case 8:
        if (!VIGetDTVStatus()) {
            return 0;
        }
        v->unk0 = &lbl_802B13C8;
        break;
    case 9:
        return 0;
    case 10:
        return 0;
    case 11:
        v->unk0 = &lbl_802B13F8;
        break;
    }
    const Struct_8015D6A8_Mode* m = v->unk0;
    v->unk4 = m->unk4;
    v->unk8 = m->unk8;
    v->unkC = m->unkC;
    v->unk14 = m->unk4;
    v->unk10 = m->unk0;
    v->unk18 = m->unk28 ? m->unkC : m->unk8;
    v->unk1C = m->unk24 ? m->unk18 : m->unk10;
    v->unk20 = v->unk0->unk24 ? v->unk0->unk1C : v->unk0->unk14;
    v->unk24 = v->unk0->unk20;
    v->unk28 = v->unk0->unk24;
    v->unk2C = v->unk0->unk28;
    v->unk30 = v->unk0->unk2C;
    return 1;
}

int fn_8015D8B4(Struct_8015D6A8* v, int progressive)
{
    v->unk28 = progressive;
    v->unk1C = progressive ? v->unk0->unk18 : v->unk0->unk10;
    v->unk20 = progressive ? v->unk0->unk1C : v->unk0->unk14;
    if (progressive) {
        v->unk2C = 0;
        v->unk18 = v->unk8;
    }
    return 1;
}

int fn_8015D914(Struct_8015D6A8* v, int letterboxed)
{
    v->unk2C = letterboxed;
    v->unk18 = letterboxed ? v->unkC : v->unk8;
    if (letterboxed) {
        v->unk28 = 0;
        v->unk1C = v->unk0->unk10;
        v->unk20 = v->unk0->unk14;
    }
    return 1;
}

int fn_8015D95C(Struct_8015D6A8* v, int w, int h)
{
    // NON-MATCHING: first draft
    if (w > v->unk0->unk4 || h > v->unk0->unk8) {
        return 0;
    }
    int lh = h * 3 >> 2;
    v->unk4 = w;
    v->unk8 = h;
    v->unkC = lh;
    v->unk14 = w;
    if (v->unk2C) {
        h = lh;
    }
    v->unk18 = h;
    return 1;
}

int fn_8015D9BC(Struct_8015D6A8* v, int w)
{
    if (w > v->unk0->unk4) {
        return 0;
    }
    v->unk4 = w;
    v->unk14 = w;
    return 1;
}

int fn_8015D9E8(Struct_8015D6A8* v, int h)
{
    // NON-MATCHING: first draft
    if (h > v->unk0->unk8) {
        return 0;
    }
    int lh = h * 3 >> 2;
    v->unk8 = h;
    v->unkC = lh;
    if (v->unk2C) {
        h = lh;
    }
    v->unk18 = h;
    return 1;
}

int fn_8015DA34(Struct_8015D6A8* v, int a)
{
    if (a != 1) {
        return 0;
    }
    v->unk30 = 1;
    return 1;
}
