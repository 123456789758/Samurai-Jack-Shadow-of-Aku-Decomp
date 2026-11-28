#ifndef JACKMAIN_UNK_80078F5C_H
#define JACKMAIN_UNK_80078F5C_H
// A point on the screen, as the text template fn_80078F5C (first copies in jackmain/frontend.cpp)
// takes and returns it. All names are placeholders (see CLAUDE.md).

struct Struct_80078F5C {
    Struct_80078F5C() {}
    Struct_80078F5C(float x, float y) : unk0(x), unk4(y) {}
    // a user-written copy constructor makes it BLKmode: assignments are word copies (as in the
    // original); the original's constructors that take one by reference still copy it as words
    Struct_80078F5C(const Struct_80078F5C& o) : unk0(o.unk0), unk4(o.unk4) {}
    Struct_80078F5C& operator+=(const Struct_80078F5C& o)
    {
        unk0 += o.unk0;
        unk4 += o.unk4;
        return *this;
    }

    float unk0;
    float unk4;
};

// A screen point moved by another
static inline Struct_80078F5C operator+(const Struct_80078F5C& a, const Struct_80078F5C& b)
{
    return Struct_80078F5C(a.unk0 + b.unk0, a.unk4 + b.unk4);
}

#endif
