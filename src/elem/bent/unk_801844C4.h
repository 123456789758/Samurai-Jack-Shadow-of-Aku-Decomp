#ifndef ELEM_BENT_UNK_801844C4_H
#define ELEM_BENT_UNK_801844C4_H
// Tasks run by a scheduler (elem/bent/unk_801844C4.cpp). Each node of the scheduler's list holds a
// chain of tasks, of which the first one runs. All names are placeholders (see CLAUDE.md).
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_801960B8.h"

class Class_801844C4;
class Class_801844C4_Node;

// Task
class Class_80184D48 {
public:
    Class_80184D48();
    virtual ~Class_80184D48();
    // Runs a step: 0 runs again, 1 ends the task, 2 moves the tasks before it to a node of their
    // own, 3 goes on to the next node, 4 ends the task and drops its node if that is now empty, 5
    // drops its node
    virtual int fn_801849B8() = 0;
    virtual void fn_80184D14();
    virtual void fn_80184D18();
    virtual int fn_80184D1C(int msg);  // nonzero if handled
    Class_801844C4_Node* fn_80184D0C();
    int fn_80184D24(int msg);

    Class_80184D48* unk0;  // next in the node's chain
    Class_801844C4_Node* unk4;  // node
};

extern "C" int fn_80184F74(Class_801844C4_Node* node, int msg);  // elem/bent/unk_80184DD0.cpp

// Node of the scheduler's list: a chain of tasks
class Class_801844C4_Node : public Class_80182020 {
public:
    Class_801844C4_Node(Class_801844C4* owner) : unkC(0), unk10(owner), unk14(0) {}
    ~Class_801844C4_Node()
    {
        while (unkC) {
            delete unkC;
        }
        unk8.fn_801960B8();
    }
    void fn_801844C4_inline(Class_80184D48* chain)  // puts a chain in front
    {
        if (chain) {
            Class_80184D48* last = chain;
            while (last->unk0) {
                last->unk4 = this;
                last = last->unk0;
            }
            last->unk0 = unkC;
            last->unk4 = this;
            unkC = chain;
        }
    }
    int fn_801844C4_inline2(int msg)  // passes msg down the chain until a task handles it
    {
        while (unkC) {
            Class_80184D48* task = unkC;
            if (task->fn_80184D1C(msg)) {
                return 1;
            }
            delete task;
        }
        return 0;
    }

    Class_801960B8 unk8;
    Class_80184D48* unkC;  // first task
    Class_801844C4* unk10;
    int unk14;
};

// Scheduler
class Class_801844C4 : public Class_8018BE6C_List {
public:
    Class_801844C4();
    ~Class_801844C4();
    void fn_801844C4();  // runs a step of every node
    void fn_801847B0();  // drops all nodes but the current one
    void fn_80184894();  // suspends all other nodes behind a task of the current one
    Class_801844C4_Node* fn_80185164(Class_80184D48* task);  // moves the tasks before task to a node of their own

    Class_801844C4_Node* unk8;  // current node
};

#endif
