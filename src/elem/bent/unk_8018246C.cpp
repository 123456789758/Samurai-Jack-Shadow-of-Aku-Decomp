#line 2 "c:/ad/jack/src/elem/bent/unk_8018246C.cpp"
// Float and byte RGBA colors, conversions between them, and the named color constants (white,
// black, red, green, blue, cyan, magenta, yellow, orange, dark and light gray) in both forms.
// All names are placeholders (see CLAUDE.md).
#include <new>

class Class_80182548;

// Declared before the class is complete, so they don't get small-data (r13) addressing even
// though they end up in .sbss
extern const Class_80182548 lbl_803C039C;
extern const Class_80182548 lbl_803C03A0;
extern const Class_80182548 lbl_803C03A4;
extern const Class_80182548 lbl_803C03A8;
extern const Class_80182548 lbl_803C03AC;
extern const Class_80182548 lbl_803C03B0;
extern const Class_80182548 lbl_803C03B4;
extern const Class_80182548 lbl_803C03B8;
extern const Class_80182548 lbl_803C03BC;
extern const Class_80182548 lbl_803C03C0;
extern const Class_80182548 lbl_803C03C4;

static inline float fn_8018246C_inline(float x, float lo, float hi)
{
    return x > lo ? (x < hi ? x : hi) : lo;
}

class Class_80182914 {
public:
    Class_80182914(float r, float g, float b, float a)
    {
        unk0 = r;
        unk4 = g;
        unk8 = b;
        unkC = a;
    }
    Class_80182914(const Class_80182548& c);
    void fn_8018246C();

    float unk0;
    float unk4;
    float unk8;
    float unkC;
};

class Class_80182548 {
public:
    Class_80182548(int r, int g, int b, int a)
    {
        unk0 = r;
        unk1 = g;
        unk2 = b;
        unk3 = a;
    }
    Class_80182548(const Class_80182914& c);

    unsigned char unk0;
    unsigned char unk1;
    unsigned char unk2;
    unsigned char unk3;
};

extern const Class_80182914 lbl_80389154;
extern const Class_80182914 lbl_80389164;
extern const Class_80182914 lbl_80389174;
extern const Class_80182914 lbl_80389184;
extern const Class_80182914 lbl_80389194;
extern const Class_80182914 lbl_803891A4;
extern const Class_80182914 lbl_803891B4;
extern const Class_80182914 lbl_803891C4;
extern const Class_80182914 lbl_803891D4;
extern const Class_80182914 lbl_803891E4;
extern const Class_80182914 lbl_803891F4;

void Class_80182914::fn_8018246C()
{
    unk0 = fn_8018246C_inline(unk0, 0.0f, 1.0f);
    unk4 = fn_8018246C_inline(unk4, 0.0f, 1.0f);
    unk8 = fn_8018246C_inline(unk8, 0.0f, 1.0f);
    unkC = fn_8018246C_inline(unkC, 0.0f, 1.0f);
}

Class_80182548::Class_80182548(const Class_80182914& c)
{
    unk0 = (int)fn_8018246C_inline(c.unk0 * 255.0f, 0.0f, 255.0f);
    unk1 = (int)fn_8018246C_inline(c.unk4 * 255.0f, 0.0f, 255.0f);
    unk2 = (int)fn_8018246C_inline(c.unk8 * 255.0f, 0.0f, 255.0f);
    unk3 = (int)fn_8018246C_inline(c.unkC * 255.0f, 0.0f, 255.0f);
}

const Class_80182914 lbl_80389154(1.0f, 1.0f, 1.0f, 1.0f);
const Class_80182914 lbl_80389164(0.0f, 0.0f, 0.0f, 1.0f);
const Class_80182914 lbl_80389174(1.0f, 0.0f, 0.0f, 1.0f);
const Class_80182914 lbl_80389184(0.0f, 1.0f, 0.0f, 1.0f);
const Class_80182914 lbl_80389194(0.0f, 0.0f, 1.0f, 1.0f);
const Class_80182914 lbl_803891A4(0.0f, 1.0f, 1.0f, 1.0f);
const Class_80182914 lbl_803891B4(1.0f, 0.0f, 1.0f, 1.0f);
const Class_80182914 lbl_803891C4(1.0f, 1.0f, 0.0f, 1.0f);
const Class_80182914 lbl_803891D4(1.0f, 0.5f, 0.0f, 1.0f);
const Class_80182914 lbl_803891E4(0.3f, 0.3f, 0.3f, 1.0f);
const Class_80182914 lbl_803891F4(0.7f, 0.7f, 0.7f, 1.0f);

const Class_80182548 lbl_803C039C(255, 255, 255, 255);
const Class_80182548 lbl_803C03A0(0, 0, 0, 255);
const Class_80182548 lbl_803C03A4(255, 0, 0, 255);
const Class_80182548 lbl_803C03A8(0, 255, 0, 255);
const Class_80182548 lbl_803C03AC(0, 0, 255, 255);
const Class_80182548 lbl_803C03B0(0, 255, 255, 255);
const Class_80182548 lbl_803C03B4(255, 0, 255, 255);
const Class_80182548 lbl_803C03B8(255, 255, 0, 255);
const Class_80182548 lbl_803C03BC(255, 128, 0, 255);
const Class_80182548 lbl_803C03C0(77, 77, 77, 255);
const Class_80182548 lbl_803C03C4(179, 179, 179, 255);

Class_80182914::Class_80182914(const Class_80182548& c)
{
    float r = c.unk0 * (1.0f / 255.0f);
    float g = c.unk1 * (1.0f / 255.0f);
    float b = c.unk2 * (1.0f / 255.0f);
    float a = c.unk3 * (1.0f / 255.0f);
    unk0 = r;
    unk4 = g;
    unk8 = b;
    unkC = a;
}
