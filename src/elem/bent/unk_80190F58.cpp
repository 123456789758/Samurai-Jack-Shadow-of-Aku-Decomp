#line 2 "c:/ad/jack/src/elem/bent/unk_80190F58.cpp"
// The timer/event manager: tasks wait in per-frame buckets (or a far list), and when their frame
// comes they are moved to the list of their priority, sorted by id and updated. All names are
// placeholders (see CLAUDE.md).
#include <new>

#include "elem/bent/unk_80190F58.h"

unsigned long lbl_803BF350 = 0;  // last id

void Class_80191558::fn_80191498(int delay)
{
    Class_80192DE8* mgr = unk8;
    int frame = mgr->unk0 + delay;
    unkC = frame;
    if (delay == 0) {
        if (mgr->unk8 < 0) {
            fn_80191558_inline4(mgr->unk31C + (frame & 63));
        } else {
            fn_80191558_inline4(mgr->unk1C + unk10_b);
        }
    } else if ((unsigned long)delay < 64) {
        fn_80191558_inline4(mgr->unk31C + (frame & 63));
    } else {
        fn_80191558_inline4(&mgr->unk91C);
    }
}

void Class_80191558::fn_8019150C()
{
    if (fn_80191558_inline()) {
        fn_801913F8();
    }
}

float Class_80191558::fn_8019154C() const
{
    return unk8->unk18;
}

Class_80191558::Class_80191558() : unk0(0), unk4(0), unk8(0), unkC(0), unk10(++lbl_803BF350)
{
    unk10_b = 0;
}

Class_80191558::Class_80191558(Class_80192DE8* mgr, int priority)
    : unk0(0), unk4(0), unk8(mgr), unkC(0), unk10(++lbl_803BF350)
{
    unk10_b = priority;
}

Class_80191558::~Class_80191558()
{
    fn_8019150C();
}

void Class_80191558::fn_80191640()
{
}

void Class_80191558::fn_80191644(Class_80192DE8* mgr)
{
    fn_8019150C();
    unk8 = mgr;
}

int Class_80191558::fn_80191688(Class_80192DE8_Node* list) const
{
    for (Class_80191558* p = list->unk0; p != list; p = p->unk0) {
        if (p == this) {
            return 1;
        }
    }
    return 0;
}

void Class_80192DE8_Node::fn_801916B8()
{
}

Class_80191558* fn_80190F58(Class_80191558* list, unsigned long n);

void Class_80192DE8_Node::fn_801916BC()
{
    unsigned long n = 0;
    int sorted = 1;
    unsigned long last = 0;
    for (Class_80191558* p = unk0; p != this; p = p->unk0) {
        if (p->unk10 < last) {
            sorted = 0;
        }
        last = p->unk10;
        n++;
    }
    if (!sorted && n > 1) {
        unk4->unk0 = 0;
        unk0 = fn_80190F58(unk0, n);
        Class_80191558* prev = this;
        for (Class_80191558* p = unk0; p != 0; p = p->unk0) {
            p->unk4 = prev;
            prev = p;
        }
        prev->unk0 = this;
        unk4 = prev;
    }
}

// Merge sort of a null-terminated list of n (>= 2) tasks by id
Class_80191558* fn_80190F58(Class_80191558* list, unsigned long n)
{
    if (n == 2) {
        Class_80191558* first = list->unk0;
        if (list->unk10 < first->unk10) {
            return list;
        }
        first->unk0 = list;
        list->unk0 = 0;
        return first;
    }
    // Split after the first n / 2
    Class_80191558* b = list;
    for (unsigned long i = n / 2 - 1; i != 0; i--) {
        b = b->unk0;
    }
    Class_80191558* p = b->unk0;
    b->unk0 = 0;
    b = p;
    if (n > 3) {
        list = fn_80190F58(list, n / 2);
    }
    b = fn_80190F58(b, n - n / 2);
    // Merge, taking runs from either list
    Class_80191558* head;
    Class_80191558* prev;
    unsigned long key;
    if (list->unk10 < b->unk10) {
        head = list;
    take_a:
        key = b->unk10;
        do {
            prev = list;
            list = list->unk0;
            if (list == 0) {
                goto a_end;
            }
        } while (list->unk10 < key);
        prev->unk0 = b;
        goto take_b;
    a_end:
        prev->unk0 = b;
        return head;
    } else {
        head = b;
    take_b:
        key = list->unk10;
        do {
            prev = b;
            b = b->unk0;
            if (b == 0) {
                goto b_end;
            }
        } while (b->unk10 < key);
        prev->unk0 = list;
        goto take_a;
    b_end:
        prev->unk0 = list;
        return head;
    }
}

void Class_80192DE8::fn_80191084(unsigned long frame, float scale)
{
    unk18 = unk14 * scale;
    while ((unsigned long)unk4 < frame) {
        unk0 = unk4++;
        int last = unk0 + 63;
        Class_80192DE8_Node* bucket = &unk31C[last & 63];
        for (Class_80191558* t = unk91C.unk0; t != &unk91C;) {
            Class_80191558* next = t->unk0;
            if (t->unkC == last) {
                t->fn_801913F8();
                t->fn_80191558_inline4(bucket);
            }
            t = next;
        }
        // The tasks of this frame go to the lists of their priority
        Class_80192DE8_Node* cur = &unk31C[unk0 & 63];
        if (cur->unk0 != cur) {
            Class_80191558* next = cur->unk0;
            do {
                Class_80191558* t = next;
                next = next->unk0;
                Class_80192DE8_Node* list = &unk1C[t->unk10_b];
                t->unk0 = list;
                t->unk4 = list->unk4;
                t->unk4->unk0 = t;
                list->unk4 = t;
            } while (next != cur);
            cur->unk4 = cur->unk0 = cur;
            for (unk8 = 0; unk8 < 32; unk8++) {
                Class_80192DE8_Node* list = &unk1C[unk8];
                if (list->unk0 != list) {
                    if (unk10) {
                        unk10(unk8);
                    }
                    list->fn_801916BC();
                    do {
                        Class_80191558* t = list->unk0;
                        list->unk0 = t->unk0;
                        list->unk0->unk4 = list;
                        t->unk0 = 0;
                        t->unk4 = 0;
                        t->fn_801916B8();
                        if (unkC) {
                            unkC();
                        }
                    } while (list->unk0 != list);
                }
            }
        }
    }
    unk8 = -1;
    unk0 = unk4;
}

Class_80192DE8::~Class_80192DE8()
{
    fn_80191838();
}

void Class_80192DE8::fn_80191838()
{
    for (int i = 0; i < 32; i++) {
        fn_801918B0(&unk1C[i]);
    }
    for (int i = 0; i < 64; i++) {
        fn_801918B0(&unk31C[i]);
    }
    fn_801918B0(&unk91C);
}

void Class_80192DE8::fn_801918B0(Class_80192DE8_Node* list)
{
    while (list->unk0 != list) {
        Class_80191558* t = list->unk0;
        t->unk4->unk0 = t->unk0;
        t->unk0->unk4 = t->unk4;
        t->unk4 = t->unk0 = 0;
        t->fn_80191640();
    }
}

int Class_80192DE8::fn_80191930(unsigned long frame, unsigned long priority)
{
    if (frame < (unsigned long)unk0) {
        return 0;
    }
    if (frame < (unsigned long)unk4) {
        return (unsigned long)unk8 < priority;
    }
    return 1;
}

Class_80192DE8_Node* Class_80192DE8::fn_8019196C(unsigned long frame, unsigned long priority)
{
    if (frame < (unsigned long)unk4) {
        return &unk1C[priority];
    }
    if (frame < (unsigned long)unk4 + 64) {
        return &unk31C[frame & 63];
    }
    return &unk91C;
}

void Class_80191558::fn_801919B4(unsigned long frame)
{
    unkC = frame;
    fn_80191558_inline4(unk8->fn_8019196C(frame, unk10_b));
}

// Last: the zero block comes after this file's own constants in .rodata (see unk_static48.h)
#include "elem/unk_static48.h"
