#ifndef ELEM_MUD_UNK_800FDB24_H
#define ELEM_MUD_UNK_800FDB24_H
// A handle to a running effect graph (elem/mud/unk_800FDB24.cpp): it is in the graph's list of
// handles, which clears it when the graph goes away. All names are placeholders (see CLAUDE.md).
#include "elem/mud/unk_800FD99C.h"
#include "elem/bent/unk_80194800.h"
#include "elem/unk_801960B8_list.h"

// Not the node graph or effect graph headers: elem/mud/unk_8012E958.cpp, which uses the handle,
// has no "NULL" from elem/mud/nodegraph.h in .rodata. The other files include them in front.
class Class_80110DEC;
class Class_8011127C;
class Class_80156C58;

class Class_800FE1A0 : public Class_801960B8_Ref<Class_8011127C> {
public:
    typedef Class_801960B8_Ref<Class_8011127C> Ref;

    Class_800FE1A0();
    ~Class_800FE1A0();
    Class_80156C58* fn_800FE1A0_inline();  // (elem/mud/unk_800FDB24.cpp)

    void fn_800FDB24(void* res, void* sound, const Class_80107BB0_Vec4* cells, unsigned long flags,
                     Class_800FDA70* parent, const Mat* m, Class_80192DE8* mgr, int priority);
    void fn_800FDDC8();  // releases the graph
    void fn_800FE22C(const char* name, const Class_80107BB0_Vec4* cells, unsigned long flags,
                     Class_800FDA70* parent, const Mat* m, Class_80192DE8* mgr, int priority);
    void fn_800FE2E8(const char* name, const Class_80107BB0_Vec4* cells, unsigned long flags,
                     Class_800FDA70* parent, const Mat* m, int priority);
    void fn_800FE3B8(int a);
    void fn_800FE404();
    void fn_800FE454(const Mat& m);
    void fn_800FE4A0(const Class_80107BB0_Vec4& cells);
    void fn_800FE4EC(const char* bone);
    int fn_800FE538();
    Class_80110DEC* fn_800FE58C(const char* name);
    bool fn_800FE5E0();  // no graph
    Class_80156C58* fn_800FE600();

    unsigned long unk8;  // flags: what to do to the graph when it's released
};

#endif
