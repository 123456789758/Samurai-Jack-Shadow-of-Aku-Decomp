#ifndef ELEM_BENT_UNK_801960B8_H
#define ELEM_BENT_UNK_801960B8_H
// Controller input (elem/bent/unk_801960B8.cpp; the per-pad helpers are in
// elem/bent/gamecube/unk_80198E48.cpp), and a parent/child link. All names are placeholders (see
// CLAUDE.md).

class Class_801960B8;

// Child of a Class_801960B8
class Class_801960B8_Child {
public:
    void fn_801960B8_inline()  // detaches it from its parent
    {
        if (unk0) {
            Class_801960B8_Child** link = (Class_801960B8_Child**)unk0;
            while (*link != this) {
                link = &(*link)->unk4;
            }
            *link = unk4;
        }
        unk0 = 0;
        unk4 = 0;
    }

    Class_801960B8* unk0;  // parent
    Class_801960B8_Child* unk4;  // next sibling
};

// Parent of a list of children
class Class_801960B8 {
public:
    Class_801960B8() : unk0(0) {}
    void fn_801960B8();  // detaches all children

    Class_801960B8_Child* unk0;  // first child
};

// Two floats (a stick position)
class Class_801991F8 {
public:
    Class_801991F8() {}
    Class_801991F8(const Class_801991F8& o)
    {
        unk0 = o.unk0;
        unk4 = o.unk4;
    }
    Class_801991F8& operator*=(float s)
    {
        unk0 *= s;
        unk4 *= s;
        return *this;
    }
    void fn_80199134_inline2(float x, float y)
    {
        unk0 = x;
        unk4 = y;
    }

    float unk0;
    float unk4;
};

// Per-pad state (0x94 bytes, 4 of them)
class Class_80199134 {
public:
    void fn_80199134_inline()
    {
        int i;
        for (i = 0; i < 3; i++) {
            unk0[i].fn_80199134_inline2(0.0f, 0.0f);
        }
        for (i = 0; i < 9; i++) {
            unk18[i] = 0.0f;
            unk3C[i] = 0.0f;
            unk64[i] = 0;
        }
        for (i = 0; i >= 0; i--) {
            unk60[i] = 0.0f;
        }
        unk88 = 0;
        unk8C = 0;
    }
    int fn_80199134_inline3(int i) const { return 0.0f < unk18[i]; }  // a button is down

    Class_801991F8 unk0[3];  // sticks, d-pad
    float unk18[9];  // buttons: A, B, X, Y, Z, L, R, Start
    float unk3C[9];  // the previous frame's
    float unk60[1];  // rumble
    int unk64[9];
    int unk88;  // connected
    int unk8C;
    int unk90;  // index
};

Class_80199134* fn_801967A8(int pad);

// elem/bent/gamecube/unk_80198E48.cpp
void fn_80198FCC();
void fn_80199134(Class_80199134* state);
void fn_801991F8(Class_801991F8* out, const Class_801991F8* in, float lo, float hi);
void fn_80199280();

#endif
