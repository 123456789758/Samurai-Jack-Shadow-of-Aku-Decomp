#line 2 "c:/ad/jack/src/elem/unk_801605F4.cpp"
// Materials (see elem/unk_801641F0.h): applying one sets the blend and alpha compare modes, the
// depth and cull modes, its textures (with a cache of GX texture objects per texture resource,
// dropped when the resource's memory moves), the texture coordinate generators and matrices, the
// TEV stages and the channels; only state that changed is sent (the cached GX state is elsewhere,
// elem/rancid). All names are placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include <math.h>
#include "elem/unk_801641F0.h"
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/debug.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);

extern "C" {
struct GXTexObj {
    char unk0[0x20];
};
struct GXTlutObj {
    char unk0[0xC];
};
void GXSetBlendMode(int type, int src, int dst, int op);
void GXSetAlphaCompare(int comp0, unsigned char ref0, int op, int comp1, unsigned char ref1);
void GXSetZCompLoc(unsigned char before);
void GXSetZMode(unsigned char compare, int func, unsigned char update);
void GXSetCullMode(int mode);
void GXInitTlutObj(GXTlutObj* obj, void* lut, int fmt, unsigned short n);
void GXInitTexObj(GXTexObj* obj, void* image, unsigned short w, unsigned short h, int fmt, int wrapS, int wrapT,
                  unsigned char mipmap);
void GXInitTexObjCI(GXTexObj* obj, void* image, unsigned short w, unsigned short h, int fmt, int wrapS, int wrapT,
                    unsigned char mipmap, unsigned long tlut);
void GXInitTexObjLOD(GXTexObj* obj, int minFilt, int magFilt, float minLod, float maxLod, float bias,
                     unsigned char clamp, unsigned char edge, int aniso);
void GXLoadPosMtxImm(const float m[3][4], unsigned long id);
void GXLoadNrmMtxImm(const float m[3][4], unsigned long id);
void GXLoadTexMtxImm(const float m[][4], unsigned long id, int type);
void GXSetCurrentMtx(unsigned long id);
void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
void PSMTX44Transpose(const float a[4][4], float t[4][4]);
unsigned long PSMTXInverse(const float a[3][4], float inv[3][4]);
void PSMTXTranspose(const float a[3][4], float t[3][4]);
struct GXColor {
    unsigned char r, g, b, a;
};
void GXSetNumTexGens(unsigned char n);
void GXSetNumTevStages(unsigned char n);
void GXSetTevOrder(int stage, int coord, int map, int color);
void GXSetTexCoordGen2(int dst, int func, int src, unsigned long mtx, unsigned char normalize, unsigned long pt);
void GXInitTexObjWrapMode(GXTexObj* obj, int s, int t);
void GXInitTexObjMaxLOD(GXTexObj* obj, float lod);
void GXInitTexObjTlut(GXTexObj* obj, unsigned long tlut);
void GXLoadTexObj(GXTexObj* obj, int map);
void GXLoadTlut(GXTlutObj* obj, unsigned long tlut);
void GXTexModeSync();
void GXFlush();
void GXSetChanAmbColor(int chan, GXColor c);
void GXSetChanMatColor(int chan, GXColor c);
void GXSetChanCtrl(int chan, unsigned char enable, int amb, int mat, unsigned long mask, int diff, int attn);
void GXSetTevColorOp(int stage, int op, int bias, int scale, unsigned char clamp, int reg);
void GXSetTevAlphaOp(int stage, int op, int bias, int scale, unsigned char clamp, int reg);
void GXSetTevColorIn(int stage, int a, int b, int c, int d);
void GXSetTevAlphaIn(int stage, int a, int b, int c, int d);
void GXSetTevColor(int reg, GXColor c);
}

// the cached GX state (elem/rancid)
extern int lbl_803C08E4;  // blend mode
extern int lbl_803C08E8;
extern int lbl_803C08EC;
extern int lbl_803C08F0;
extern int lbl_803C08F4;  // alpha compare
extern unsigned char lbl_803C08F8;
extern int lbl_803C08FC;
extern int lbl_803C0900;
extern unsigned char lbl_803C0904;
extern unsigned char lbl_803C0905;  // z compare location
extern unsigned char lbl_803C0906;  // z mode
extern int lbl_803C0908;
extern unsigned char lbl_803C090C;
extern int lbl_803C0910;  // cull mode
extern int lbl_803C0914;  // current matrix
extern int lbl_803C0348;
extern float lbl_8037F130[4][4];  // the view
extern float lbl_8037F0F0[4][4];  // the model
extern float lbl_803B8DD0[3][4];  // the loaded position matrix
extern float lbl_803B8FB0[3][4];  // the loaded normal matrix
extern Vec lbl_8037F3B0;
extern int lbl_8037F3C4;  // textures used this frame
extern int lbl_8037F3C8;  // their size (KB)

int fn_80164840(int fmt);  // a texture format
int fn_80164894(int fmt);  // a color index format
int fn_801648A0(int fmt);  // a palette format
void fn_80195D10(const Mat& m, const Vec& p, Vec4& out);
int fn_80196058(const Mat& a, const Mat& b);  // equal

// A texture resource
struct Struct_80160A64 {
    struct Class_8016445C* unk0;  // its GX objects
    char unk4[0x4];
    unsigned char unk8;  // format
    unsigned char unk9;  // number of images
    unsigned char unkA;
    unsigned char unkB;  // mip levels
    unsigned short unkC;  // width
    unsigned short unkE;  // height
    int unk10;  // its palette (self-relative, 1 for none)
    int unk14[1];  // its images (self-relative)
};

struct Struct_8016445C_Tex {
    GXTexObj unk0;
    int unk20;  // the frame it was last used
};

struct Struct_8016445C_Tlut {
    GXTlutObj unk0;
    int unkC;  // the frame it was last used
};

// A texture resource's GX objects
struct Class_8016445C : public Class_80182020 {
    Class_8016445C(Struct_80160A64* t);
    ~Class_8016445C();

    Struct_80160A64* unk8;
    Struct_8016445C_Tex* unkC;
    Struct_8016445C_Tlut* unk10;
};

extern Class_80182020 lbl_803C0320;  // all GX texture objects

// A self-relative pointer, and one that can be null (1)
static inline void* fn_801605F4_rel(const int* p)
{
    return (char*)p + *p;
}

static inline void* fn_801605F4_rel1(const int* p)
{
    return *p == 1 ? 0 : fn_801605F4_rel(p);
}

Class_8016445C::Class_8016445C(Struct_80160A64* t)
{
    unk8 = t;
    unkC = t->unk9 ? new Struct_8016445C_Tex[t->unk9] : 0;
    unk10 = (int*)fn_801605F4_rel1(&t->unk10) ? new Struct_8016445C_Tlut : 0;
    fn_801821CC(&lbl_803C0320, this);
}

Class_8016445C::~Class_8016445C()
{
    unk8->unk0 = 0;
    if (unkC) {
        delete[] unkC;
    }
    delete unk10;
}

// Drops the GX objects of textures in memory that moves
class Class_8016099C : public Class_8018C4F8 {
public:
    virtual void fn_8018C66C(Class_8018C5B0* obj);
    virtual ~Class_8016099C()
    {
    }
};

struct Struct_8037EDF4 {
    Struct_8037EDF4(float a, float b, float c, float d, float e, float f, float g, float h, float i, float j, float k,
                    float l, float m, float n, float o, float p)
    {
        unk0[0][0] = a;
        (*(unk0 + 0))[1] = b;
        unk0[0][2] = c;
        (*(unk0[0] + 3)) = d;
        unk0[1][0] = e;
        unk0[1][1] = f;
        unk0[1][2] = g;
        unk0[1][3] = h;
        unk0[2][0] = i;
        unk0[2][1] = j;
        unk0[2][2] = k;
        unk0[2][3] = l;
        unk0[3][0] = m;
        unk0[3][1] = n;
        (*(unk0 + 3))[2] = o;
        unk0[3][3] = p;
    }

    float unk0[4][4];
};

int lbl_802B1468[9] = {0, 0, 1, 2, 3, 4, 5, 6, 7};  // alpha compare functions
Class_80182020 lbl_803C0320;  // all GX texture objects
Class_8016099C lbl_8037EDE8;
Struct_8037EDF4 lbl_8037EDF4(0.5f, 0.0f, 0.0f, 0.0f, 0.0f, -0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.5f, 0.5f, 0.0f,
                             1.0f);  // projected textures
Mat lbl_8037EE34[8];  // the texture stages' projections
float lbl_8037F034[4][4];     // the last view and model
int lbl_8037F074[8];          // the texture stages' kinds
int lbl_803BF260 = 0;  // number of texture stages
int lbl_803BF264 = 0;  // the texture matrices changed
int lbl_803BF268 = 0;  // frame

static inline void fn_801605F4_inline(int type, int src, int dst, int op)  // blend mode
{
    if (lbl_803C08E4 != type || lbl_803C08E8 != src || lbl_803C08EC != dst || lbl_803C08F0 != op) {
        lbl_803C08E4 = type;
        lbl_803C08E8 = src;
        lbl_803C08EC = dst;
        lbl_803C08F0 = op;
        GXSetBlendMode(type, src, dst, op);
    }
}

static inline void fn_801605F4_inline2(int comp0, unsigned char ref0, int op, int comp1, unsigned char ref1)  // alpha compare
{
    if (lbl_803C08F4 != comp0 || lbl_803C08F8 != ref0 || lbl_803C08FC != op || lbl_803C0900 != comp1 ||
        lbl_803C0904 != ref1) {
        lbl_803C08F4 = comp0;
        lbl_803C08F8 = ref0;
        lbl_803C08FC = op;
        lbl_803C0900 = comp1;
        lbl_803C0904 = ref1;
        GXSetAlphaCompare(comp0, ref0, op, comp1, ref1);
    }
}

static inline void fn_801605F4_inline3(unsigned char before)  // z compare location
{
    if (lbl_803C0905 != before) {
        lbl_803C0905 = before;
        GXSetZCompLoc(before);
    }
}

void fn_801605F4(const Class_801641F0* m)
{
    int mode = m->unk0;
    if (mode != 0) {
        int src, dst;
        switch (mode) {
        case 1:
            src = 0;
            dst = 2;
            break;
        case 2:
            src = 2;
            dst = 2;
            break;
        case 3:
            src = 1;
            dst = 1;
            break;
        case 4:
            src = 4;
            dst = 5;
            break;
        case 5:
            src = 4;
            dst = 1;
            break;
        case 6:
            src = 1;
            dst = 5;
            break;
        case 10:
            src = 0;
            dst = 4;
            break;
        default:
            fn_801969F4("This blend mode makes no sense");
        }
        fn_801605F4_inline(1, src, dst, 0xF);
    } else {
        fn_801605F4_inline(0, 4, 5, 0);
    }
    int a = m->unk4;
    if (a != 0) {
        fn_801605F4_inline2(lbl_802B1468[a], (int)floor(m->unk8 * 255.0f), 0, 7, 0);
        fn_801605F4_inline3(0);
    } else {
        fn_801605F4_inline2(7, 0, 0, 7, 0);
        fn_801605F4_inline3(1);
    }
}

void Class_801641F0::fn_801608F4()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 32 of 42 instructions differ,
    // starting before the call to Class_801641F0::fn_80164744.
    unk18C[0].unk0 = 3;
    unk18C[0].unk8 = 4;
    unk108 = 1;
    unk10C[0].unk0 = 3;
    unk10C[0].unk8 = 1;
    unk18C[0].unk4 = 1;
    unk104 = 1;
    unk10C[0].unk4 = 1;
    fn_80164744(0, 0, 0, 0);
    unk2FC = 0;
    for (int i = 0; i < 8; i++) {
        unk64[i].unk10 = 0;
        *(int*)&unk10C[i].unkC = 0;
        *(int*)&unk18C[i].unkC = 0;
        unk2CC[i] = 0;
    }
}

void Class_8016099C::fn_8018C66C(Class_8018C5B0* obj)
{
    // NON-MATCHING: sched1 moves the null test and the 0 for the store up into the range test's
    // block (the original's loop wasn't a scheduling region: more RTL there)
    Class_80182020_It it(lbl_803C0320.next);
    while (it != Class_80182020_It(&lbl_803C0320)) {
        Class_8016445C* e = static_cast<Class_8016445C*>(it.unk0);
        ++it;
        if ((char*)e->unk8 >= (char*)obj->fn_8018C5B0_inline2() &&
            (char*)e->unk8 < (char*)obj->fn_8018C5B0_inline2() + obj->fn_8018C5B0_inline3()) {
            delete e;
        }
    }
}

void fn_80160A64(Class_801641F0* m, Struct_80160A64* t, int image)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 86 of 211 instructions differ
    // (ours has 11 fewer), starting before the call to fn_8018C670.
    if (!t->unk0) {
        if (lbl_8037EDE8.empty()) {
            fn_8018C670(&lbl_8037EDE8);
        }
        t->unk0 = new Class_8016445C(t);
        int* const pal = (int*)fn_801605F4_rel1(&t->unk10);
        if (pal) {
            void* lut = fn_801605F4_rel1(pal);
            GXInitTlutObj(&t->unk0->unk10->unk0, lut, fn_801648A0(((unsigned char*)pal)[6]), *(unsigned short*)(pal + 1));
        }
        for (int i = 0; i < t->unk9; i++) {
            GXTexObj* obj = &t->unk0->unkC[i].unk0;
            int* off = &t->unk14[i * t->unkA * t->unkB];
            void* img = fn_801605F4_rel1(off);
            if (pal) {
                GXInitTexObjCI(obj, img, t->unkC, t->unkE, fn_80164894(t->unk8), 1, 1, 0, 0);
            } else {
                GXInitTexObj(obj, img, t->unkC, t->unkE, fn_80164840(t->unk8), 1, 1, 0);
            }
            if (t->unkB >= 2) {
                GXInitTexObjLOD(obj, pal ? 4 : 5, 1, 0.0f, (float)(t->unkB - 1), 0.0f, 0, 0, 0);
            } else {
                GXInitTexObjLOD(obj, 1, 1, 0.0f, 1.0f, 0.0f, 0, 0, 0);
            }
        }
    }
    Struct_8016445C_Tex* e = &t->unk0->unkC[image];
    if (e->unk20 != lbl_803BF268) {
        e->unk20 = lbl_803BF268;
        lbl_8037F3C4++;
        lbl_8037F3C8 += (t->unkC * t->unkE) / 1024;
    }
    Struct_8016445C_Tlut* l = t->unk0->unk10;
    if (l && l->unkC != lbl_803BF268) {
        l->unkC = lbl_803BF268;
    }
}

static inline void fn_80160DB0_inline(unsigned char compare, int func, unsigned char update)  // z mode
{
    if (lbl_803C0906 != compare || lbl_803C0908 != func || lbl_803C090C != update) {
        lbl_803C090C = update;
        lbl_803C0906 = compare;
        lbl_803C0908 = func;
        GXSetZMode(compare, func, update);
    }
}

static inline void fn_80160DB0_inline2(int mode)  // cull mode
{
    if (lbl_803C0910 != mode) {
        lbl_803C0910 = mode;
        GXSetCullMode(mode);
    }
}

void fn_80160DB0(const Class_801641F0* m)
{
    unsigned long f = m->unkC;
    int update = 0;
    if (f & 1) {
        update = 1;
    }
    if (f & 0x10) {
        fn_80160DB0_inline(1, 7, update);
    } else if (f & 0x20) {
        fn_80160DB0_inline(1, 3, update);
    } else if (f & 0x40) {
        fn_80160DB0_inline(1, 6, update);
    } else if (f & 0x80) {
        fn_80160DB0_inline(1, 2, update);
    }
    f = m->unkC;
    if (f & 0x10000) {
        fn_80160DB0_inline2(0);
    } else if (f & 0x20000) {
        fn_80160DB0_inline2(1);
    } else if (f & 0x40000) {
        fn_80160DB0_inline2(2);
    }
    if (m->unkC & 0x100) {
        lbl_803C0348 = 0;
    } else {
        lbl_803C0348 = 1;
    }
}

static inline void fn_80160FD0_inline2(float* a, const float* b)
{
    for (int i = 0; i < 12; i++) {
        a[i] = b[i];
    }
}

// The same 3x4 matrix (NON-MATCHING: the original's loops pre-increment both pointers and keep no
// result value)
static inline int fn_80160FD0_inline4(const float* a, const float* b)
{
    for (int i = 0; i < 12; i++) {
        if (*a++ != *b++) {
            return 0;
        }
    }
    return 1;
}

static inline Mat fn_80160FD0_inline3(const Mat& a, const Mat& b)  // a product
{
    Mat r;
    PSMTX44Concat(a.unk0, b.unk0, r.unk0);
    return r;
}

void fn_80160FD0()
{
    // NON-MATCHING: an if/else is laid out the other way round; 105 of 346 instructions differ
    // (ours has 15 more), starting before the call to PSMTX44Concat.
    Mat m = fn_80160FD0_inline3(*(const Mat*)lbl_8037F130, *(const Mat*)lbl_8037F0F0);
    fn_80195D10(m, lbl_8037F3B0, *(Vec4*)m[3]);
    if (fn_80196058(*(const Mat*)lbl_8037F034, m) != 1) {
        *(Mat*)lbl_8037F034 = m;
        PSMTX44Transpose(m.unk0, m.unk0);
        if (!fn_80160FD0_inline4(lbl_803B8DD0[0], m.unk0[0])) {
            fn_80160FD0_inline2(lbl_803B8DD0[0], m.unk0[0]);
            GXLoadPosMtxImm((const float(*)[4])m.unk0, 0);
        }
        float inv[3][4];
        float n[3][4];
        PSMTXInverse((const float(*)[4])m.unk0, inv);
        PSMTXTranspose(inv, n);
        if (!fn_80160FD0_inline4(lbl_803B8FB0[0], n[0])) {
            fn_80160FD0_inline2(lbl_803B8FB0[0], n[0]);
            GXLoadNrmMtxImm(n, 0);
        }
        if (lbl_803C0914 != 0) {
            lbl_803C0914 = 0;
            GXSetCurrentMtx(0);
        }
        lbl_803BF264 = 1;
    }
    if (lbl_803BF264) {
        for (int i = 0; lbl_803BF260 > i; i++) {
            switch (lbl_8037F074[i]) {
            case 7: {
                Mat t;
                t = fn_80160FD0_inline3(*(const Mat*)lbl_8037F130, lbl_8037EE34[i]);
                fn_80195D10(t, lbl_8037F3B0, *(Vec4*)t[3]);
                t.fn_801949D4_inline2(2, Vec4(t.unk0[0][3], t.unk0[1][3], t.unk0[2][3], t.unk0[3][3]));
                PSMTX44Transpose(t.unk0, t.unk0);
                GXLoadTexMtxImm(t.unk0, i * 3 + 0x21, 0);
                break;
            }
            case 4: {
                Mat t;
                t = fn_80160FD0_inline3(*(const Mat*)lbl_8037F130, lbl_8037EE34[i]);
                fn_80195D10(t, lbl_8037F3B0, *(Vec4*)t[3]);
                PSMTX44Transpose(t.unk0, t.unk0);
                GXLoadTexMtxImm(t.unk0, i * 3 + 0x21, 0);
                break;
            }
            }
        }
        lbl_803BF264 = 0;
    }
}

// The cached GX state (reset by elem/unk_8016AD5C.cpp)
struct Struct_803B9190 {  // a TEV stage, 0x54
    int unk0;  // color op: operation, bias, scale, clamp, register
    int unk4;
    int unk8;
    unsigned char unkC;
    int unk10;
    int unk14[4];  // color inputs
    int unk24;     // alpha op
    int unk28;
    int unk2C;
    unsigned char unk30;
    int unk34;
    int unk38[4];  // alpha inputs
    int unk48;     // order: coordinates, map, color channel
    int unk4C;
    int unk50;
};

struct Struct_803B96D0 {  // a texture coordinate generator
    int unk0;  // function
    int unk4;  // source
    int unk8;  // matrix
    unsigned char unkC;  // normalize
    int unk10;
};

struct Struct_803B9770 {  // a color channel
    GXColor unk0;  // ambient
    unsigned char unk4;  // the ambient color is stale
    unsigned char unk5;  // the material color is
    GXColor unk6;  // material
    unsigned char unkA;  // enabled
    int unkC;   // ambient source
    int unk10;  // material source
    int unk14;  // lights
    int unk18;  // diffuse function
    int unk1C;  // attenuation function
};

struct Struct_803B9890 {  // a TEV color register
    short unk0[4];
};

extern Struct_803B9190 lbl_803B9190[16];
extern Struct_803B96D0 lbl_803B96D0[8];
extern Struct_803B9770 lbl_803B9770[9];
extern Struct_803B9890 lbl_803B9890[4];
extern unsigned char lbl_803C0918;  // number of texture coordinate generators
extern unsigned char lbl_803C0919;  // number of TEV stages
extern int lbl_803BF270;  // vertex lighting: 0 none, 1-2 lit, 3 environment mapped (elem/rancid)
extern Vec4 lbl_80389164;  // the background color
extern float lbl_8037F4B4[4][4];  // the water effect's parameters (elem/rancid)
extern float lbl_8037F4F4[4][4];
extern Vec4 lbl_8037F534;
extern Vec4 lbl_8037F544;
// (extern: emitted where it is defined, so the file's .sdata2 objects come before
// elem/unk_static88.h's block as in the original)
extern const GXColor lbl_803C2BB8 = {0, 0, 0, 0};
extern const GXColor lbl_803C2BBC = {0, 0, 0, 0};
extern const GXColor lbl_803C2BC0 = {0xFF, 0xFF, 0xFF, 0xFF};
extern const int lbl_803C2BC4 = 0;  // unreferenced

struct Struct_8016A194;
Vec4* fn_8016A194(Vec4* out, int n, Struct_8016A194** lights, const Vec4& scale, const Vec4& ambScale,
                  const Vec4& ambAdd, int vtxColor);
void fn_801691C8(float f, int on);

static inline void fn_801614FC_inline(int stage, int coord, int map, int color)  // TEV order
{
    if (lbl_803B9190[stage].unk48 != coord || lbl_803B9190[stage].unk4C != map || lbl_803B9190[stage].unk50 != color) {
        lbl_803B9190[stage].unk48 = coord;
        lbl_803B9190[stage].unk4C = map;
        lbl_803B9190[stage].unk50 = color;
        GXSetTevOrder(stage, coord, map, color);
    }
}

static inline void fn_801614FC_inline2(int coord, int func, int src, int mtx)  // texture coordinates
{
    if (lbl_803B96D0[coord].unk0 != func || lbl_803B96D0[coord].unk4 != src || lbl_803B96D0[coord].unk8 != mtx ||
        lbl_803B96D0[coord].unkC != 0 || 0x3C != lbl_803B96D0[coord].unk10) {
        lbl_803B96D0[coord].unk0 = func;
        lbl_803B96D0[coord].unk4 = src;
        lbl_803B96D0[coord].unk8 = mtx;
        lbl_803B96D0[coord].unkC = 0;
        lbl_803B96D0[coord].unk10 = 0x3C;
        GXSetTexCoordGen2(coord, func, src, mtx, 0, 0x7D);
    }
}

static inline void fn_801614FC_inline3(int chan, GXColor c)  // ambient color
{
    if (lbl_803B9770[chan].unk0.r != c.r || lbl_803B9770[chan].unk0.g != c.g || lbl_803B9770[chan].unk0.b != c.b || lbl_803B9770[chan].unk0.a != c.a || 0 != lbl_803B9770[chan].unk4) {
        lbl_803B9770[chan].unk4 = 0;
        lbl_803B9770[chan].unk0 = c;
        GXSetChanAmbColor(chan, c);
    }
}

static inline void fn_801614FC_inline4(int chan, GXColor c)  // material color
{
    if (lbl_803B9770[chan].unk6.r != c.r || lbl_803B9770[chan].unk6.g != c.g || lbl_803B9770[chan].unk6.b != c.b || lbl_803B9770[chan].unk6.a != c.a || 0 != lbl_803B9770[chan].unk5) {
        lbl_803B9770[chan].unk5 = 0;
        lbl_803B9770[chan].unk6 = c;
        GXSetChanMatColor(chan, c);
    }
}

static inline void fn_801614FC_inline5(int chan, int amb)  // a channel lit by nothing
{
    if (lbl_803B9770[chan].unkA != 1 || lbl_803B9770[chan].unkC != amb || lbl_803B9770[chan].unk10 != 0 || lbl_803B9770[chan].unk14 != 0 || 0 != lbl_803B9770[chan].unk18 || 2 != lbl_803B9770[chan].unk1C) {
        (*(lbl_803B9770 + chan)).unk1C = 2;
        lbl_803B9770[chan].unk14 = 0;
        lbl_803B9770[chan].unk18 = 0;
        lbl_803B9770[chan].unk10 = 0;
        lbl_803B9770[chan].unkA = 1;
        (*(lbl_803B9770 + chan)).unkC = amb;
        GXSetChanCtrl(chan, 1, amb, 0, 0, 0, 2);
    }
}

static inline void fn_801614FC_inline6(int stage, int op, int bias, int scale, int reg)
{
    if (lbl_803B9190[stage].unk0 != op || lbl_803B9190[stage].unk4 != bias || lbl_803B9190[stage].unk8 != scale || lbl_803B9190[stage].unkC != 1 || reg != lbl_803B9190[stage].unk10) {
        lbl_803B9190[stage].unk4 = bias;
        lbl_803B9190[stage].unk8 = scale;
        lbl_803B9190[stage].unk0 = op;
        (*(lbl_803B9190 + stage)).unkC = 1;
        lbl_803B9190[stage].unk10 = reg;
        GXSetTevColorOp(stage, op, bias, scale, 1, reg);
    }
}

static inline void fn_801614FC_inline7(int stage, int a, int b, int c, int d)
{
    if (lbl_803B9190[stage].unk14[0] != a || (*(lbl_803B9190[stage].unk14 + 1)) != b || lbl_803B9190[stage].unk14[2] != c || lbl_803B9190[stage].unk14[3] != d) {
        lbl_803B9190[stage].unk14[3] = d;
        (*(lbl_803B9190 + stage)).unk14[0] = a;
        lbl_803B9190[stage].unk14[1] = b;
        lbl_803B9190[stage].unk14[2] = c;
        GXSetTevColorIn(stage, a, b, c, d);
    }
}

static inline void fn_801614FC_inline8(int stage, int op, int bias, int scale, int reg)
{
    if (lbl_803B9190[stage].unk24 != op || lbl_803B9190[stage].unk28 != bias || lbl_803B9190[stage].unk2C != scale || lbl_803B9190[stage].unk30 != 1 || lbl_803B9190[stage].unk34 != reg) {
        lbl_803B9190[stage].unk24 = op;
        lbl_803B9190[stage].unk28 = bias;
        lbl_803B9190[stage].unk2C = scale;
        (*(lbl_803B9190 + stage)).unk30 = 1;
        lbl_803B9190[stage].unk34 = reg;
        GXSetTevAlphaOp(stage, op, bias, scale, 1, reg);
    }
}

static inline void fn_801614FC_inline9(int stage, int a, int b, int c, int d)
{
    if ((*(lbl_803B9190[stage].unk38 + 0)) != a || (*(lbl_803B9190[stage].unk38 + 1)) != b || lbl_803B9190[stage].unk38[2] != c || lbl_803B9190[stage].unk38[3] != d) {
        lbl_803B9190[stage].unk38[0] = a;
        (*(lbl_803B9190[stage].unk38 + 1)) = b;
        lbl_803B9190[stage].unk38[2] = c;
        lbl_803B9190[stage].unk38[3] = d;
        GXSetTevAlphaIn(stage, a, b, c, d);
    }
}

static inline unsigned char fn_801614FC_inline10(float c)  // a color component as a byte
{
    int i = (int)floor(c * 256.0f);
    int r;
    if (i > 0) {
        r = 0xFF;
        if (r > i) {
            r = i;
        }
    } else {
        r = 0;
    }
    return r;
}

static inline void fn_801614FC_inline11(int reg, const Vec4& v)  // a TEV color register
{
    GXColor c;
    c.r = fn_801614FC_inline10(v.unk0);
    c.g = fn_801614FC_inline10(v.unk4);
    c.b = fn_801614FC_inline10(v.unk8);
    c.a = fn_801614FC_inline10(v.unkC);
    if ((*(lbl_803B9890[reg].unk0 + 0)) != c.r || (*(lbl_803B9890[reg].unk0 + 1)) != c.g || lbl_803B9890[reg].unk0[2] != c.b || c.a != lbl_803B9890[reg].unk0[3]) {
        lbl_803B9890[reg].unk0[3] = c.a;
        (*(lbl_803B9890 + reg)).unk0[0] = c.r;
        lbl_803B9890[reg].unk0[1] = c.g;
        lbl_803B9890[reg].unk0[2] = c.b;
        GXSetTevColor(reg, c);
    }
}

// a texture matrix for 2D coordinates from a 4x4 one
static inline void fn_801614FC_inline12(Mat& t, const Mat* m, int i)
{
    (*(t.unk0[0] + 0)) = m->unk0[0][0];
    t.unk0[0][1] = (*(m->unk0[1] + 0));
    t.unk0[1][0] = m->unk0[0][1];
    t.unk0[0][2] = m->unk0[3][0];
    (*(t.unk0 + 0))[3] = 0.0f;
    t.unk0[1][1] = m->unk0[1][1];
    t.unk0[1][2] = m->unk0[3][1];
    t.unk0[1][3] = 0.0f;
    GXLoadTexMtxImm(t.unk0, i * 3 + 0x21, 1);
}

// A matrix product
static inline Mat fn_801614FC_inline15(const float a[4][4], const float b[4][4])
{
    Mat r;
    PSMTX44Concat(a, b, r.unk0);
    return r;
}

// a color input of an operation
static inline int fn_801614FC_inline13(int s, int reg)
{
    switch (s) {
    case 1:
        return 6;  // the lit color (C2)
    case 2:
        return 0;  // the previous stage
    case 4:
        return reg;  // the texture
    case 3:
        return 8;
    }
    return 15;
}

// an alpha input of an operation
static inline int fn_801614FC_inline14(int s, int reg)
{
    switch (s) {
    case 1:
        return 5;  // rasterized
    case 2:
        return 0;  // the previous stage
    case 4:
        return reg;  // the texture
    case 3:
        return 4;
    }
    return 7;
}

int Class_801641F0::fn_801614FC(int flag)
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; an if/else is laid out the
    // other way round; 1798 of 2886 instructions differ (ours has 9 more), starting before the call
    // to fn_80160DB0.
    int i;
    Mat tm;  // a texture stage's matrix
    lbl_803BF270 = 0;
    fn_80160DB0(this);
    unsigned char n = unk104 + 1;
    if (n != lbl_803C0918) {
        lbl_803C0918 = n;
        GXSetNumTexGens(n);
    }
    fn_801614FC_inline(0, 0xFF, 0xFF, 4);
    lbl_803BF260 = unk104;
    for (i = 0; i < lbl_803BF260; i++) {
        if (unk64[i].unk8) {
            Struct_80160A64* t = (Struct_80160A64*)(*(unk64 + i)).unk8;
            int f = (int)floor(unk64[i].unkC);
            unsigned int images = t->unk9;
            int img;
            if (f < 0) {
                img = images - (((images - (f + 1)) % images) + 1);
            } else {
                img = (unsigned int)f % images;
            }
            fn_80160A64(this, t, img);
            Struct_8016445C_Tlut* tl = t->unk0->unk10;
            GXTexObj* obj = &t->unk0->unkC[img].unk0;
            GXInitTexObjWrapMode(obj, !(unk64[i].unk4 & 0x40000), !(unk64[i].unk4 & 0x80000));
            if (!(!(unk64[i].unk4 & 0x1000000))) {
                GXInitTexObjMaxLOD(obj, 0.0f);
            } else {
                GXInitTexObjMaxLOD(obj, t->unkB - 1);
            }
            int coord = i + 1;
            if (tl) {
                GXTexModeSync();
                GXFlush();
                GXLoadTlut(&tl->unk0, coord);
                GXInitTexObjTlut(obj, coord);
            }
            GXLoadTexObj(obj, coord);
            lbl_8037F074[i] = unk64[i].unk0;
            int id = i * 3 + 0x21;
            switch (unk64[i].unk0) {
            case 0:
            case 1:
                if (unk64[i].unk10) {
                    fn_801614FC_inline12(tm, unk64[i].unk10, i);
                    fn_801614FC_inline2(coord, 1, 4, id);
                } else {
                    fn_801614FC_inline2(coord, 1, 4, 0x3C);
                }
                break;
            case 2:
                if (!unk64[i].unk10) {
                    fn_801614FC_inline2(coord, 1, 5, 0x3C);
                } else {
                    fn_801614FC_inline12(tm, unk64[i].unk10, i);
                    fn_801614FC_inline2(coord, 1, 5, id);
                }
                break;
            case 3:
            case 6:
                fn_801614FC_inline2(coord, 1, 1, 0x3C);
                break;
            case 7: {
                // projected in the world
                Mat* p = &lbl_8037EE34[i];
                if ((*(unk64 + i)).unk10) {
                    *p = *unk64[i].unk10;
                    tm = fn_801614FC_inline15(lbl_8037F130, unk64[i].unk10->unk0);
                } else {
                    *p = lbl_8038AE7C;
                    tm = *(const Mat*)lbl_8037F130;
                }
                lbl_803BF264 = 1;
                fn_801614FC_inline2(coord, 0, 0, id);
                break;
            }
            case 4: {
                // projected from the eye
                Mat* p = &lbl_8037EE34[i];
                if (unk64[i].unk10) {
                    *p = fn_801614FC_inline15(lbl_8037F0F0, unk64[i].unk10->unk0);
                    tm = fn_801614FC_inline15(fn_801614FC_inline15(lbl_8037F130, lbl_8037F0F0).unk0, unk64[i].unk10->unk0);
                } else {
                    *p = *(const Mat*)lbl_8037F0F0;
                    tm = fn_801614FC_inline15(lbl_8037F130, lbl_8037F0F0);
                }
                *p = tm;
                lbl_803BF264 = 1;
                fn_801614FC_inline2(coord, 0, 0, id);
                break;
            }
            case 8:
                lbl_803BF270 = 1;
                if (!unk64[i].unk10) {
                    fn_801614FC_inline2(coord, 1, 5, 0x3C);
                } else {
                    fn_801614FC_inline12(tm, unk64[i].unk10, i);
                    fn_801614FC_inline2(coord, 1, 5, id);
                }
                break;
            case 5:
                lbl_803BF270 = 2;
                if (!unk64[i].unk10) {
                    fn_801614FC_inline2(coord, 1, 5, 0x3C);
                } else {
                    fn_801614FC_inline12(tm, unk64[i].unk10, i);
                    fn_801614FC_inline2(coord, 1, 5, id);
                }
                break;
            case 10:
                // its refraction
                *(Mat*)lbl_8037F4F4 = *unk64[i].unk10;
                lbl_8037F544 = unk24C[i];
                lbl_803BF270 = 3;
                fn_801614FC_inline2(coord, 1, 4, 0x3C);
                break;
            case 9:
                // the water's reflection
                *(Mat*)lbl_8037F4B4 = *unk64[i].unk10;
                lbl_8037F534 = unk24C[i];
                lbl_803BF270 = 3;
                fn_801614FC_inline2(coord, 1, 5, 0x3C);
                break;
            case 11:
                fn_801614FC_inline2(coord, 10, 0x13, 0x3C);
                break;
            }
            fn_801614FC_inline(coord, coord, coord, 4);
        } else {
            fn_801614FC_inline(i + 1, 0xFF, 0xFF, 4);
        }
    }
    for (i = unk104 + 1; i < 8; i++) {
        fn_801614FC_inline(i, 0xFF, 0xFF, 4);
    }

    // the lighting
    int lit = 0;
    Vec4 amb;
    if (!(!(unkC & 0x200))) {
        fn_801691C8(0.01f, 1);
        fn_801614FC_inline3(4, lbl_803C2BB8);
        fn_801614FC_inline4(4, lbl_803C2BB8);
        amb = lbl_80389164;
        fn_801614FC_inline5(4, 0);
    } else {
        fn_801691C8(0.0f, 0);
        if (unkC & 0x1000) {
            lit = 1;
            Vec4 r;
            fn_8016A194(&r, unk40, (Struct_8016A194**)unk44, unk20, unk10, unk30, flag);
            amb = r;
        } else {
            fn_801614FC_inline3(4, lbl_803C2BBC);
            fn_801614FC_inline4(4, lbl_803C2BC0);
            amb = lbl_80389164;
            fn_801614FC_inline5(4, flag == 0);
        }
    }

    // which color registers are taken
    int used[3];
    memset(used, 0, sizeof(used));
    n = unk108 + 1;
    if (lbl_803C0919 != n) {
        lbl_803C0919 = n;
        GXSetNumTevStages(n);
    }
    int keep = 1;
    if (!lit) {
        keep = 0;
        for (i = 0; i < unk108; i++) {
            if (unk10C[i].unk0 == 1 || unk10C[i].unk8 == 1) {
                keep = 1;
                break;
            }
            if (unk10C[i].unkC == 1) {
                break;
            }
        }
        if (!keep) {
            for (i = 0; i < unk108; i++) {
                if (unk18C[i].unk0 == 1 || unk18C[i].unk8 == 1) {
                    keep = 1;
                    break;
                }
                if (unk18C[i].unkC == 1) {
                    break;
                }
            }
        }
    }
    // the first stage: the lit color, kept in the third register when an operation needs it
    if (keep) {
        fn_801614FC_inline6(0, 0, 0, 0, 3);
        used[2] = 1;
    } else {
        fn_801614FC_inline6(0, 0, 0, 0, 0);
    }
    if (lit) {
        fn_801614FC_inline11(2, amb);
        fn_801614FC_inline7(0, 15, 10, 12, 4);
        used[1] = 1;
    } else {
        fn_801614FC_inline7(0, 15, 10, 12, 15);
    }
    fn_801614FC_inline8(0, 0, 0, 0, 3);
    fn_801614FC_inline9(0, 5, 6, 6, 7);
    if (unk2FC) {
        fn_801614FC_inline11(1, unk2EC);
        used[0] = 1;
    }

    // the operations' colors
    int ccolor[8];
    int calpha[8];
    int aalpha[8];
    for (i = 0; i < unk108; i++) {
        int c = 2;
        int ca = 3;
        int a = 1;
        if ((*(unk2CC + i))) {
            if (!used[0]) {
                used[0] = 1;
                fn_801614FC_inline11(1, unk24C[i]);
            } else if (!used[1]) {
                used[1] = 1;
                fn_801614FC_inline11(2, unk24C[i]);
                c = 4;
                ca = 5;
                a = 2;
            } else {
                used[2] = 1;
                fn_801614FC_inline11(3, unk24C[i]);
                ca = 7;
                a = 3;
                c = 6;
            }
        }
        aalpha[i] = a;
        ccolor[i] = c;
        calpha[i] = ca;
    }

    // the operations' stages
    for (i = 0; i < unk108; i++) {
        int stage = i + 1;
        const Struct_801641F0_Op& o = unk10C[i];
        int x = fn_801614FC_inline13(o.unk0, ccolor[i]);
        int y = fn_801614FC_inline13(o.unk8, ccolor[i]);
        int a = 15;
        int b = x;
        int c = y;
        int d = 15;
        int op = 0;
        int bias = 0;
        int scale = 0;
        switch (o.unk4) {
        case 1:
            break;
        case 2:
            scale = 1;
            break;
        case 5:
            scale = 2;
            break;
        case 3:
            d = y;
            c = 12;
            break;
        case 4:
            a = y;
            d = x;
            b = 15;
            c = x;
            break;
        case 9:
            a = y;
            c = 11;
            break;
        case 0x18:
            scale = 1;
            c = 9;
            break;
        case 0x19:
            c = 9;
            break;
        case 10:
            a = y;
            c = 9;
            break;
        case 11:
            a = y;
            c = calpha[i];
            break;
        case 12:
            break;
        case 13:
            a = y;
            c = 1;
            break;
        case 0x16:
            d = x;
            b = 15;
            c = 15;
            break;
        case 0x17:
            d = y;
            b = 15;
            c = 15;
            break;
        case 6:
            bias = 1;
            a = x;
            b = y;
            c = 12;
            break;
        case 7:
            bias = 1;
            scale = 1;
            a = x;
            b = y;
            c = 12;
            break;
        case 8:
            op = 1;
            d = x;
            b = 12;
            break;
        case 15:
            d = 0;
            b = 1;
            c = 8;
            break;
        }
        int reg = 0;
        switch (o.unkC) {
        case 0:
            reg = 0;
            break;
        case 1:
            reg = 3;
            break;
        }
        fn_801614FC_inline6(stage, op, bias, scale, reg);
        fn_801614FC_inline7(stage, a, b, c, d);

        const Struct_801641F0_Op& p = unk18C[i];
        x = fn_801614FC_inline14(p.unk0, aalpha[i]);
        y = fn_801614FC_inline14(p.unk8, aalpha[i]);
        a = 7;
        b = x;
        c = y;
        d = 7;
        op = 0;
        bias = 0;
        scale = 0;
        switch (p.unk4) {
        case 1:
            break;
        case 2:
            scale = 1;
            break;
        case 5:
            scale = 2;
            break;
        case 3:
            d = y;
            c = 6;
            break;
        case 4:
            a = y;
            d = x;
            b = 7;
            c = x;
            break;
        case 9:
            a = y;
            c = 5;
            break;
        case 0x18:
            scale = 1;
            c = 4;
            break;
        case 10:
            a = y;
            c = 4;
            break;
        case 11:
            a = y;
            c = aalpha[i];
            break;
        case 13:
            a = y;
            c = 0;
            break;
        case 0x16:
            d = x;
            b = 7;
            c = 7;
            break;
        case 0x17:
            d = y;
            b = 7;
            c = 7;
            break;
        case 6:
            bias = 1;
            a = x;
            b = y;
            c = 6;
            break;
        case 7:
            c = 6;
            bias = 1;
            scale = 1;
            a = x;
            b = y;
            break;
        case 8:
            op = 1;
            d = x;
            b = 6;
            break;
        case 15:
            break;
        }
        reg = 0;
        switch (p.unkC) {
        case 0:
            reg = 0;
            break;
        case 1:
            reg = 3;
            break;
        }
        fn_801614FC_inline8(stage, op, bias, scale, reg);
        fn_801614FC_inline9(stage, a, b, c, d);
    }
    fn_801605F4(this);
    return 1;
}

Class_801641F0::Class_801641F0()
{
    // NON-MATCHING: 24 of 44 instructions differ (ours has 1 fewer).
    unk0 = 0;
    unk4 = 7;
    unkC = 0x4020021;
    unk8 = 0.1f;
    unk2FC = 0;
    for (int i = 0; i < 8; i++) {
        unk10C[i].unkC = 0;
        unk18C[i].unkC = 0;
        unk2CC[i] = 0;
    }
}

void Class_801641F0::fn_801643E0(const Vec4& c)
{
    unk2EC = c;
    unk2FC = 1;
}

void Class_801641F0::fn_80164410(int i, const Vec4& c)
{
    unk24C[i] = c;
    (unk2CC[i]) = 1;
}

int Class_801641F0::fn_8016444C()
{
    return unk108;
}

void Class_801641F0::fn_80164454(int n)
{
    unk108 = n;
}

void fn_80164574(Struct_80160A64* t)
{
    if (t->unk0) {
        delete t->unk0;
    }
}

void fn_801645E8()
{
    // NON-MATCHING: the original reads the first element through the symbol (`lwz r31,
    // lbl_803C0320@sda21`); ours goes through the list address kept for the loop test
    while (!lbl_803C0320.empty()) {
        Class_8016445C* e = static_cast<Class_8016445C*>(lbl_803C0320.next);
        if (e) {
            delete e;
        }
    }
}

int Class_801641F0::fn_801646C8()
{
    return 1;
}

void fn_801646D0(const float m[4][4], float out[2][4])
{
    float b = m[1][0];
    float a = m[0][0];
    float c = m[0][1];
    out[0][0] = a;
    out[0][1] = b;
    out[0][2] = m[3][0];
    out[0][3] = 0.0f;
    out[1][0] = c;
    out[1][1] = m[1][1];
    out[1][2] = m[3][1];
    out[1][3] = 0.0f;
}

void fn_80164714()
{
    memset(lbl_8037F034, 0, sizeof(lbl_8037F034));
}

void Class_801641F0::fn_80164744(int i, void* tex, int a, int b)
{
    unk64[i].unk0 = a;
    unk64[i].unk4 = b;
    unk64[i].unk8 = tex;
}

int fn_80164764(unsigned long a, unsigned long b)
{
    return b < a;
}

#include "elem/unk_static88.h"
