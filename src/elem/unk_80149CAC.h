#ifndef ELEM_UNK_80149CAC_H
#define ELEM_UNK_80149CAC_H
// A simulated object (elem/unk_8014928C.cpp): a 0x58-byte base (probably a bounding box tree
// node), a timer task at 0x58, whose vtable pointer (0x6C) it shares, and the list of what refers
// to it at 0x70 (platformnode.cpp's references downcast from it). Only what other files use is
// declared so far. All names are placeholders (see CLAUDE.md).
#include "elem/bent/unk_80190F58.h"
#include "elem/bent/unk_801960B8.h"
#include "elem/unk_801960B8_list.h"
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_8018D6C8.h"
#include "elem/bent/unk_8017E22C.h"

struct Struct_80132914_Zone;

// Its first 0x58 bytes have the layout of a leaf of the sim's bounding box tree
// (Class_8017DEF8, elem/bent/unk_8017CF2C.h: a node and the node joining it to the tree), whose
// constructors build each box (a call of fn_80039DD0) and clear the parent and tree pointers.
// The tree's classes are 8-aligned (a long long key), which would move every field after this
// base; the original's offsets show a 4-aligned base. Still, every sim object the original
// allocates has a size that is a multiple of 8 (0x98, 0xC8, 0x140, ...), so some member it has
// is probably 8-aligned; derived classes that come out 4 bytes short get a trailing char[4].
struct Struct_80149CAC_Node {
    Struct_80149CAC_Node() : unk20(0), unk24(0) {}

    Class_80039DD0 unk0;    // bounds
    unsigned long unk18[2];  // key
    void* unk20;            // parent
    void* unk24;            // tree
};

struct Struct_80149CAC {
    Struct_80149CAC_Node unk0;   // the leaf
    Struct_80149CAC_Node unk28;  // the node joining it to the tree
    void* unk50[2];
};

class Class_80149CAC : public Struct_80149CAC, public Class_80191558, public Class_801960B8_List {
public:
    Class_80149CAC();
    virtual ~Class_80149CAC();  // fn_8014A4B4
    virtual void fn_801916B8();  // fn_8014A3D0
    virtual void fn_8014A2CC(Struct_80132914_Zone* old, Struct_80132914_Zone* cell);  // its cell changed
    virtual int fn_8014A2D8();
    virtual Vec fn_8014A8BC(const Vec& p) const;  // a world point in its own space
    virtual Vec fn_8014A8DC(const Vec& p) const;  // one of its points in the world
    virtual Vec fn_8014A2F0() const;
    virtual Quat fn_8014A354() const;
    virtual Vec fn_8014A37C() const;              // velocity
    virtual Vec fn_8014A398(const Vec& p) const;  // the velocity of a world point
    virtual int fn_8014A3B4();
    virtual float fn_8014A3BC();  // radius (elem/mud/cellportalgraph.cpp)
    virtual int fn_8014A3C8();
    virtual int fn_8014A8A4(const void* seg, void* hit);  // raycast
    virtual int fn_8014A8B4(int a, void* b, int c, void* d);
    virtual int fn_8014A8AC(void* a, const Mat* m, unsigned long mask, void* out);  // swept test
    virtual int fn_8014A3D4(void* out);  // what to show about it under the camera (jackmain/game.cpp)
    virtual void fn_8014A904(struct Struct_8014A904* out);  // its state
    virtual void fn_8014A464(const void* e);  // tells it about a contact
    virtual void fn_80149D58();  // asks for an update

    void fn_8014A8FC(unsigned long flags);  // sets the flags
    void fn_8014A67C(Struct_80132914_Zone* cell);  // moves it to a cell

    int unk74;
    Struct_80132914_Zone* unk78;  // its cell
    Vec unk7C;  // position
    unsigned long unk88;  // flags
    unsigned short unk8C;  // flags
    char unk8E[0x2];
};

// Sets some of the flags at 0x8C. Not a member: this file's vtable would emit it.
inline void fn_80149CAC_inline(Class_80149CAC* o, unsigned long flags)
{
    o->unk8C |= flags;
}

#endif
