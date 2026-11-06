#line 2 "c:/ad/jack/src/elem/bent/unk_801844C4.cpp"
// Task scheduler. All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/bent/unk_801844C4.h"

// Moves src's nodes to the end of dst
static inline void fn_801844C4_inline(Class_80182020* dst, Class_80182020* src)
{
    Class_80182020* first = src->next;
    if (first != src) {
        fn_80182258(src);
        fn_80182234(dst->prev, first);
    }
}

// Task holding the suspended nodes of a scheduler; gives them back when it runs
class Class_801849B8 : public Class_80184D48 {
public:
    ~Class_801849B8();
    int fn_801849B8();
    int fn_80184D1C(int msg);

    Class_801844C4* unkC;
    Class_8018BE6C_List unk10;
};

Class_801844C4_Node* Class_80184D48::fn_80184D0C()
{
    return unk4;
}

void Class_80184D48::fn_80184D14()
{
}

void Class_80184D48::fn_80184D18()
{
}

int Class_80184D48::fn_80184D1C(int msg)
{
    return 0;
}

int Class_80184D48::fn_80184D24(int msg)
{
    return fn_80184F74(unk4, msg);
}

Class_80184D48::Class_80184D48()
{
    unk0 = 0;
    unk4 = 0;
}

Class_80184D48::~Class_80184D48()
{
    if (unk4) {
        Class_80184D48** link = &unk4->unkC;
        while (*link != this) {
            link = &(*link)->unk0;
        }
        *link = unk0;
    }
}

void Class_801844C4::fn_801844C4()
{
    Class_8018BE6C_It it;
    for (it = begin(); it != end();) {
        Class_801844C4_Node* node = (Class_801844C4_Node*)it.unk0;
        unk8 = node;
        Class_80184D48* task = node->unkC;
        if (!task) {
            ++it;
            delete unk8;
            continue;
        }
        switch (task->fn_801849B8()) {
        case 1:
            delete task;
            break;
        case 4: {
            Class_8018BE6C_It next = it;
            ++next;
            delete task;
            if (!unk8->unkC) {
                delete unk8;
            }
            it = next;
            break;
        }
        case 2: {
            Class_80184D48* first = task->unk4->unkC;
            Class_80184D48* prev = first;
            if (task != first) {
                while (prev->unk0 != task) {
                    prev = prev->unk0;
                }
                unk8->unkC = task;
                prev->unk0 = 0;
                Class_801844C4_Node* split = new Class_801844C4_Node(this);
                fn_801821CC(this, split);
                split->fn_801844C4_inline(first);
            }
            break;
        }
        case 5:
            ++it;
            delete unk8;
            break;
        case 3:
            ++it;
            break;
        case 0:
            break;
        }
    }
    unk8 = 0;
}

void Class_801844C4::fn_801847B0()
{
    Class_8018BE6C_It it;
    for (it = begin(); it != end();) {
        Class_801844C4_Node* node = (Class_801844C4_Node*)it.unk0;
        if (node == unk8) {
            ++it;
            continue;
        }
        ++it;
        delete node;
    }
}

void Class_801844C4::fn_80184894()
{
    Class_8018BE6C_It it;
    for (it = begin(); it != end(); ++it) {
        Class_80184D48* task = ((Class_801844C4_Node*)it.unk0)->unkC;
        if (task) {
            task->fn_80184D14();
        }
    }
    Class_801849B8* suspended = new Class_801849B8;
    suspended->unkC = this;
    fn_801844C4_inline(&suspended->unk10, this);
    fn_801821CC(this, unk8);
    unk8->fn_801844C4_inline(suspended);
}

int Class_801849B8::fn_801849B8()
{
    Class_8018BE6C_It it;
    for (it = unk10.begin(); it != unk10.end(); ++it) {
        Class_80184D48* task = ((Class_801844C4_Node*)it.unk0)->unkC;
        if (task) {
            task->fn_80184D18();
        }
    }
    fn_801844C4_inline(unkC, &unk10);
    Class_801844C4_Node* node = unk4;
    delete this;
    if (node->unkC) {
        node->unkC->fn_80184D18();
    }
    return 0;
}

Class_801849B8::~Class_801849B8()
{
    while (!unk10.empty()) {
        delete (Class_801844C4_Node*)unk10.next;
    }
}

int Class_801849B8::fn_80184D1C(int msg)
{
    Class_8018BE6C_It it;
    for (it = unk10.begin(); it != unk10.end(); ++it) {
        if (((Class_801844C4_Node*)it.unk0)->unkC) {
            ((Class_801844C4_Node*)it.unk0)->unkC->fn_80184D18();
        }
        ((Class_801844C4_Node*)it.unk0)->fn_801844C4_inline2(msg);
    }
    fn_801844C4_inline(unkC, &unk10);
    return 0;
}
