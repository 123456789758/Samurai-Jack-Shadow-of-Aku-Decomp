#ifndef ELEM_MUD_UNK_800FCEF8_H
#define ELEM_MUD_UNK_800FCEF8_H
// A transform (matrix and scale) that nodes can follow, and the node that follows one
// (elem/mud/unk_800FCEF8.cpp). All names are placeholders (see CLAUDE.md).
#pragma interface
#include "elem/bent/unk_80194800.h"
#include "elem/mud/nodegraph.h"

class Class_800FD498;

class Class_800FD1E0 {
public:
    Class_800FD1E0() { fn_800FD270(); }
    void fn_800FD21C() {}
    float fn_800FD220() const { return unk44; }
    Class_800FD498* fn_800FD228() { return unk40; }
    const Class_800FD498* fn_800FD230() const { return unk40; }

    void fn_800FD270();
    void fn_800FD2B0(unsigned long flags);  // marks the followers dirty
    void fn_800FD30C(const Mat& m);
    void fn_800FD408(float scale);
    virtual Vec fn_800FD474() const;
    virtual int fn_800FD490();

    Mat unk0;
    Class_800FD498* unk40;  // first follower
    float unk44;            // scale
};

class Class_800FD498 : public Class_80110DEC {
public:
    Class_800FD498();
    virtual int fn_801109CC() {}
    virtual int fn_801109C4() {}
    Class_800FD1E0* fn_800FD260() { return unk1C; }
    Class_800FD498* fn_800FD268() { return unk20; }

    virtual int fn_80110F74(Struct_80110F74* ctx);
    float fn_800FD568();
    const Mat& fn_800FD588();
    void fn_800FD5A0(Class_800FD1E0* t);

    Class_800FD1E0* unk1C;  // the transform it follows
    Class_800FD498* unk20;  // the next follower
};

// What a node's fn_801109DC returns: a node that follows a transform and is one
class Class_801109DC : public Class_800FD498, public Class_800FD1E0 {
};

#endif
